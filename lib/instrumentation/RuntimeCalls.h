#ifndef PALLAS_RV_RUNTIME_CALLS_H
#define PALLAS_RV_RUNTIME_CALLS_H

#include "AnnotationSites.h"

namespace pallas::instrumentation {

void emitFailure(const AnnotationSite &site, llvm::Instruction *before);

}

#endif
