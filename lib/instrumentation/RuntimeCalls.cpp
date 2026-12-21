#include "RuntimeCalls.h"

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Module.h>

namespace pallas::instrumentation {

namespace {

using irspec::ClauseKind;

llvm::StringRef failureKind(ClauseKind kind) {
    switch (kind) {
    case ClauseKind::Requires:
        return "Precondition";
    case ClauseKind::Ensures:
        return "Postcondition";
    case ClauseKind::Assert:
        return "Assertion";
    }

    llvm_unreachable("Unknown clause kind");
}

}

void emitFailure(const AnnotationSite &site, llvm::Instruction *before) {
    auto kind = failureKind(site.clause->kind);
    auto &function = *site.block->function;
    const auto &location = site.clause->location;
    llvm::IRBuilder<> builder(before);

    auto callee = function.getParent()->getOrInsertFunction(
        "pallas_rv_fail", builder.getVoidTy(), builder.getPtrTy(),
        builder.getPtrTy(), builder.getPtrTy(), builder.getInt32Ty(),
        builder.getInt32Ty());

    builder.CreateCall(callee,
                       {
                           builder.CreateGlobalStringPtr(kind),
                           builder.CreateGlobalStringPtr(function.getName()),
                           builder.CreateGlobalStringPtr(location.file),
                           builder.getInt32(location.line),
                           builder.getInt32(location.column),
                       });
}

}
