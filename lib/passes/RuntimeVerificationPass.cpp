#include "pallas/rv/passes/RuntimeVerificationPass.h"

#include "pallas/rv/instrumentation/Instrumentation.h"
#include "pallas/rv/irspec/SpecMetadata.h"

#include <llvm/IR/Module.h>

llvm::PreservedAnalyses
pallas::RuntimeVerificationPass::run(llvm::Module &module,
                                     llvm::ModuleAnalysisManager &) {
    auto blocks = pallas::irspec::readAnnotations(module);
    if (!blocks) {
        module.getContext().emitError(llvm::toString(blocks.takeError()));
        return llvm::PreservedAnalyses::all();
    }

    auto changed =
        pallas::instrumentation::instrumentAnnotations(module, *blocks);
    if (!changed) {
        module.getContext().emitError(llvm::toString(changed.takeError()));
        return llvm::PreservedAnalyses::all();
    }

    return *changed ? llvm::PreservedAnalyses::none()
                    : llvm::PreservedAnalyses::all();
}
