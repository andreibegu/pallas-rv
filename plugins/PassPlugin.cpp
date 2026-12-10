#include "pallas/rv/passes/RuntimeVerificationPass.h"

#include <llvm/Passes/PassBuilder.h>
#include <llvm/Passes/PassPlugin.h>

extern "C" LLVM_ATTRIBUTE_WEAK llvm::PassPluginLibraryInfo
llvmGetPassPluginInfo() {
    return {LLVM_PLUGIN_API_VERSION, "PallasRuntimeVerification", "0.1",
            [](llvm::PassBuilder &builder) {
                builder.registerPipelineParsingCallback(
                    [](llvm::StringRef name, llvm::ModulePassManager &manager,
                       llvm::ArrayRef<llvm::PassBuilder::PipelineElement>) {
                        if (name != "pallas-rv") {
                            return false;
                        }
                        manager.addPass(pallas::RuntimeVerificationPass());
                        return true;
                    });
            }};
}
