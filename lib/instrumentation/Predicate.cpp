#include "Predicate.h"

#include <llvm/ADT/MapVector.h>
#include <llvm/IR/InstIterator.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Module.h>

namespace pallas::instrumentation {

namespace {

struct ResultBinding {
    llvm::SmallVector<llvm::CallInst *> calls;
    llvm::SmallVector<const AnnotationSite *> sites;
};

llvm::Function *addResultParameter(llvm::Function &wrapper,
                                   llvm::ArrayRef<llvm::CallInst *> results) {
    auto params = wrapper.getFunctionType()->params();
    llvm::SmallVector<llvm::Type *> types(params);
    types.push_back(results.front()->getType());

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

    auto *resultArg = predicate->getArg(params.size());
    for (auto *call : results) {
        call->replaceAllUsesWith(resultArg);
        call->eraseFromParent();
    }

    wrapper.replaceAllUsesWith(predicate);
    wrapper.eraseFromParent();

    return predicate;
}

}

llvm::Error preparePredicates(llvm::ArrayRef<AnnotationSite> sites) {
    llvm::MapVector<llvm::Function *, ResultBinding> bindings;

    for (const auto &site : sites) {
        bindings[site.clause->predicate].sites.push_back(&site);
    }

    for (auto &[wrapper, binding] : bindings) {
        for (auto &instruction : llvm::instructions(wrapper)) {
            auto *call = llvm::dyn_cast<llvm::CallInst>(&instruction);
            auto *callee = call ? call->getCalledFunction() : nullptr;
            if (!callee || !callee->hasMetadata("pallas.specLib")) {
                continue;
            }

            if (!irspec::isResult(*callee)) {
                return llvm::createStringError(
                    llvm::inconvertibleErrorCode(),
                    "Unsupported specification call @" + callee->getName());
            }

            for (auto *site : binding.sites) {
                if (site->clause->kind != irspec::ClauseKind::Ensures ||
                    call->getType() != site->block->function->getReturnType()) {
                    return llvm::createStringError(
                        llvm::inconvertibleErrorCode(),
                        "Invalid result in @" + wrapper->getName());
                }
            }

            binding.calls.push_back(call);
        }
    }

    for (auto &[wrapper, binding] : bindings) {
        if (binding.calls.empty()) {
            continue;
        }

        auto *predicate = addResultParameter(*wrapper, binding.calls);
        for (auto *site : binding.sites) {
            site->clause->predicate = predicate;
            site->clause->usesResult = true;
        }
    }

    return llvm::Error::success();
}

}
