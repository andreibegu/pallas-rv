#include "Predicate.h"

#include "Expression.h"

#include <llvm/ADT/MapVector.h>
#include <llvm/ADT/STLExtras.h>
#include <llvm/IR/InstIterator.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Module.h>
#include <llvm/Transforms/Utils/Local.h>

namespace pallas::instrumentation {

namespace {

struct PredicateBinding {
    llvm::SmallVector<llvm::CallInst *> results;
    OldValues oldValues;
    llvm::MapVector<llvm::CallInst *, Expression> shortCircuits;
    llvm::MapVector<irspec::Clause *, llvm::Function *> clauses;

    bool needsParameters() const {
        return !oldValues.calls.empty() || !results.empty();
    }
};

llvm::Error analyzePredicate(llvm::Function &wrapper,
                             PredicateBinding &binding) {
    using irspec::SpecOperator;

    for (auto &instruction : llvm::instructions(wrapper)) {
        auto *call = llvm::dyn_cast<llvm::CallInst>(&instruction);
        auto *callee = call ? call->getCalledFunction() : nullptr;
        if (!callee) {
            continue;
        }

        switch (irspec::specOperator(*callee)) {
        case SpecOperator::None:
            continue;
        case SpecOperator::And:
        case SpecOperator::Or:
        case SpecOperator::Imply:
            if (!collectShortCircuitRhs(*call, binding.shortCircuits[call])) {
                return llvm::createStringError(
                    llvm::inconvertibleErrorCode(),
                    "Unsupported short-circuit operand in @" +
                        wrapper.getName());
            }
            break;
        case SpecOperator::Old:
            if (!binding.oldValues.collect(*call)) {
                return llvm::createStringError(
                    llvm::inconvertibleErrorCode(),
                    "Unsupported old expression in @" + wrapper.getName());
            }
            break;
        case SpecOperator::Result:
            binding.results.push_back(call);
            break;
        case SpecOperator::Unsupported:
            return llvm::createStringError(llvm::inconvertibleErrorCode(),
                                           "Unsupported specification call @" +
                                               callee->getName());
        }
    }

    for (auto [clause, function] : binding.clauses) {
        if (clause->kind != irspec::ClauseKind::Ensures &&
            binding.needsParameters()) {
            return llvm::createStringError(
                llvm::inconvertibleErrorCode(),
                "Only postconditions can use old or result in @" +
                    function->getName());
        }

        for (auto *result : binding.results) {
            if (result->getType() != function->getReturnType() ||
                result->getType()->isVoidTy()) {
                return llvm::createStringError(llvm::inconvertibleErrorCode(),
                                               "Invalid result in @" +
                                                   function->getName());
            }
        }
    }

    return llvm::Error::success();
}

llvm::Function *addPredicateParameters(llvm::Function &wrapper,
                                       const PredicateBinding &binding) {
    auto params = wrapper.getFunctionType()->params();
    llvm::SmallVector<llvm::Type *> types(params);
    for (auto *call : binding.oldValues.calls) {
        types.push_back(call->getType());
    }
    if (!binding.results.empty()) {
        types.push_back(binding.results.front()->getType());
    }

    auto *type = llvm::FunctionType::get(wrapper.getReturnType(), types, false);
    auto *predicate = llvm::Function::Create(
        type, llvm::Function::InternalLinkage, "", wrapper.getParent());

    predicate->setAttributes(wrapper.getAttributes());
    predicate->takeName(&wrapper);
    predicate->setSubprogram(wrapper.getSubprogram());
    predicate->splice(predicate->end(), &wrapper);

    for (auto &arg : wrapper.args()) {
        arg.replaceAllUsesWith(predicate->getArg(arg.getArgNo()));
    }

    unsigned index = params.size();
    for (auto *call : binding.oldValues.calls) {
        auto *value = call->getArgOperand(0);
        call->replaceAllUsesWith(predicate->getArg(index++));
        call->eraseFromParent();
        if (llvm::isa<llvm::Instruction>(value)) {
            llvm::RecursivelyDeleteTriviallyDeadInstructions(value);
        }
    }

    for (auto *call : binding.results) {
        call->replaceAllUsesWith(predicate->getArg(index));
        call->eraseFromParent();
    }

    wrapper.replaceAllUsesWith(predicate);
    wrapper.eraseFromParent();

    return predicate;
}

}

llvm::Error preparePredicates(llvm::ArrayRef<AnnotationSite> sites) {
    llvm::MapVector<llvm::Function *, PredicateBinding> bindings;

    for (const auto &site : sites) {
        bindings[site.clause->predicate].clauses[site.clause] =
            site.block->function;
    }

    for (auto &[wrapper, binding] : bindings) {
        if (auto error = analyzePredicate(*wrapper, binding)) {
            return error;
        }
    }

    for (auto &[wrapper, binding] : bindings) {
        // Move outer operands before splitting nested ones.
        for (auto &[call, rhs] : llvm::reverse(binding.shortCircuits)) {
            lowerShortCircuit(*call, rhs);
        }

        if (!binding.needsParameters()) {
            continue;
        }

        if (!binding.oldValues.calls.empty()) {
            for (auto [clause, function] : binding.clauses) {
                binding.oldValues.capture(*clause, *function);
            }
        }

        auto *predicate = addPredicateParameters(*wrapper, binding);
        for (auto [clause, function] : binding.clauses) {
            clause->predicate = predicate;
            clause->usesResult = !binding.results.empty();
        }
    }

    return llvm::Error::success();
}

}
