#ifndef PALLAS_RV_TRACE_INSTRUMENTATION_H
#define PALLAS_RV_TRACE_INSTRUMENTATION_H

#include "pallas/rv/irspec/SpecMetadata.h"

#include <llvm/ADT/ArrayRef.h>
#include <llvm/Support/Error.h>

namespace pallas::instrumentation {
llvm::Expected<bool>
insertTraces(llvm::Module &module,
             llvm::ArrayRef<irspec::AnnotationBlock> blocks);
}

#endif
