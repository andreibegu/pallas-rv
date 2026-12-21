#include "ContractCheck.h"

#include "RuntimeCalls.h"

#include <llvm/IR/DebugInfoMetadata.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/Transforms/Utils/BasicBlockUtils.h>

namespace pallas::instrumentation {

void emitCheck(const AnnotationSite &site) {
    const auto &clause = *site.clause;
    llvm::IRBuilder<> builder(site.before);
    if (auto *scope = site.block->function->getSubprogram()) {
        builder.SetCurrentDebugLocation(
            llvm::DILocation::get(builder.getContext(), clause.location.line,
                                  clause.location.column, scope));
    }

    llvm::SmallVector<llvm::Value *> args;
    for (auto *arg : clause.arguments) {
        if (auto *slot = llvm::dyn_cast<llvm::AllocaInst>(arg)) {
            arg = builder.CreateLoad(slot->getAllocatedType(), slot);
        }
        args.push_back(arg);
    }

    if (clause.usesResult) {
        args.push_back(
            llvm::cast<llvm::ReturnInst>(site.before)->getReturnValue());
    }

    auto *holds = builder.CreateCall(clause.predicate, args);
    if (clause.predicate->hasRetAttribute(llvm::Attribute::ZExt)) {
        holds->addRetAttr(llvm::Attribute::ZExt);
    }

    auto *failure = llvm::SplitBlockAndInsertIfThen(builder.CreateNot(holds),
                                                    site.before, true);
    emitFailure(site, failure);
}

}
