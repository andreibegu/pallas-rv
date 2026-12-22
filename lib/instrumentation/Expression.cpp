#include "Expression.h"

#include <llvm/ADT/DenseMap.h>
#include <llvm/IR/IRBuilder.h>

namespace pallas::instrumentation {

namespace {

bool collectExpression(llvm::Value *value, Expression &expression) {
    auto *inst = llvm::dyn_cast<llvm::Instruction>(value);
    if (!inst || expression.contains(inst)) {
        return true;
    }

    if (auto *load = llvm::dyn_cast<llvm::LoadInst>(inst)) {
        if (!load->isSimple()) {
            return false;
        }
    } else if (!llvm::isa<llvm::BinaryOperator, llvm::UnaryOperator,
                          llvm::CastInst, llvm::CmpInst,
                          llvm::GetElementPtrInst, llvm::SelectInst>(inst)) {
        return false;
    }

    for (auto &operand : inst->operands()) {
        if (!collectExpression(operand, expression)) {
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
        !collectExpression(call.getArgOperand(0), instructions)) {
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

}
