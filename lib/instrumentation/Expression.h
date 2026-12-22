#ifndef PALLAS_RV_EXPRESSION_H
#define PALLAS_RV_EXPRESSION_H

#include "pallas/rv/irspec/SpecMetadata.h"

#include <llvm/ADT/SetVector.h>
#include <llvm/IR/Instructions.h>

namespace pallas::instrumentation {

using Expression = llvm::SmallSetVector<llvm::Instruction *, 8>;

struct OldValues {
    llvm::SmallVector<llvm::CallInst *> calls;
    Expression instructions;

    bool collect(llvm::CallInst &call);
    void capture(irspec::Clause &clause, llvm::Function &function) const;
};

bool collectShortCircuitRhs(llvm::CallInst &call, Expression &rhs);
void lowerShortCircuit(llvm::CallInst &call, const Expression &rhs);

}

#endif
