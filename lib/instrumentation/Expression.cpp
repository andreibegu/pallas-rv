#include "Expression.h"

#include <llvm/ADT/DenseMap.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/Transforms/Utils/BasicBlockUtils.h>

namespace pallas::instrumentation {

namespace {

bool collectExpression(llvm::Value *value, Expression &expression,
                       const llvm::BasicBlock *rhsBlock) {
    auto *inst = llvm::dyn_cast<llvm::Instruction>(value);
    if (!inst || expression.contains(inst)) {
        return true;
    }

    if (auto *call = llvm::dyn_cast<llvm::CallInst>(inst)) {
        auto *callee = call->getCalledFunction();
        if (!rhsBlock || !callee) {
            return false;
        }

        using irspec::SpecOperator;
        auto op = irspec::specOperator(*callee);
        if (op == SpecOperator::Result) {
            return true;
        }
        if (op == SpecOperator::Old) {
            return call->arg_size() == 1 &&
                   !llvm::isa<llvm::Instruction>(call->getArgOperand(0));
        }
        if (op != SpecOperator::And && op != SpecOperator::Or &&
            op != SpecOperator::Imply) {
            return false;
        }
    } else if (auto *load = llvm::dyn_cast<llvm::LoadInst>(inst)) {
        if (!load->isSimple()) {
            return false;
        }
    } else if (!llvm::isa<llvm::BinaryOperator, llvm::UnaryOperator,
                          llvm::CastInst, llvm::CmpInst,
                          llvm::GetElementPtrInst, llvm::SelectInst>(inst)) {
        return false;
    }

    if (rhsBlock && inst->getParent() != rhsBlock) {
        return false;
    }

    for (auto &operand : inst->operands()) {
        if (!collectExpression(operand, expression, rhsBlock)) {
            return false;
        }
    }

    expression.insert(inst);
    return true;
}

}

bool OldValues::collect(llvm::CallInst &call) {
    if (call.arg_size() != 1 ||
        call.getType() != call.getArgOperand(0)->getType() ||
        !collectExpression(call.getArgOperand(0), instructions, nullptr)) {
        return false;
    }

    calls.push_back(&call);
    return true;
}

void OldValues::capture(irspec::Clause &clause,
                        llvm::Function &function) const {
    llvm::IRBuilder<> builder(&*function.getEntryBlock().getFirstInsertionPt());
    llvm::DenseMap<llvm::Value *, llvm::Value *> values;
    for (auto &arg : clause.predicate->args()) {
        values[&arg] = clause.arguments[arg.getArgNo()];
    }

    for (auto *inst : instructions) {
        auto *copy = inst->clone();
        copy->setDebugLoc({});
        for (auto &operand : copy->operands()) {
            if (auto *mapped = values.lookup(operand.get())) {
                operand.set(mapped);
            }
        }
        values[inst] = builder.Insert(copy, "old");
    }

    for (auto *call : calls) {
        auto *value = call->getArgOperand(0);
        auto *mapped = values.lookup(value);
        clause.arguments.push_back(mapped ? mapped : value);
    }
}

bool collectShortCircuitRhs(llvm::CallInst &call, Expression &rhs) {
    if (call.arg_size() != 2 || !call.getType()->isIntegerTy(1) ||
        !call.getArgOperand(0)->getType()->isIntegerTy(1) ||
        !call.getArgOperand(1)->getType()->isIntegerTy(1) ||
        !collectExpression(call.getArgOperand(1), rhs, call.getParent())) {
        return false;
    }

    for (auto *inst : rhs) {
        if (inst == call.getArgOperand(0)) {
            return false;
        }

        for (auto *user : inst->users()) {
            if (user != &call &&
                !rhs.contains(llvm::cast<llvm::Instruction>(user))) {
                return false;
            }
        }
    }

    return true;
}

void lowerShortCircuit(llvm::CallInst &call, const Expression &rhs) {
    auto op = irspec::specOperator(*call.getCalledFunction());
    llvm::IRBuilder<> builder(&call);
    auto *condition = call.getArgOperand(0);
    if (op == irspec::SpecOperator::Or) {
        condition = builder.CreateNot(condition);
    }

    auto *head = call.getParent();
    auto *thenTerminator =
        llvm::SplitBlockAndInsertIfThen(condition, &call, false);
    for (auto *inst : rhs) {
        inst->moveBefore(thenTerminator);
    }

    builder.SetInsertPoint(&call);
    auto *result = builder.CreatePHI(builder.getInt1Ty(), 2, "shortcircuit");
    result->addIncoming(builder.getInt1(op != irspec::SpecOperator::And), head);
    result->addIncoming(call.getArgOperand(1), thenTerminator->getParent());
    call.replaceAllUsesWith(result);
    call.eraseFromParent();
}

}
