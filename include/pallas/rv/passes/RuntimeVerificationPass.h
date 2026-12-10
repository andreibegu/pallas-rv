#ifndef PALLAS_RV_RUNTIME_VERIFICATION_PASS_H
#define PALLAS_RV_RUNTIME_VERIFICATION_PASS_H

#include <llvm/IR/PassManager.h>

namespace pallas {
class RuntimeVerificationPass
    : public llvm::PassInfoMixin<RuntimeVerificationPass> {
  public:
    llvm::PreservedAnalyses run(llvm::Module &module,
                                llvm::ModuleAnalysisManager &analyses);
};
}

#endif
