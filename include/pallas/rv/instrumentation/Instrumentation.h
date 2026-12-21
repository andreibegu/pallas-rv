#ifndef PALLAS_RV_INSTRUMENTATION_H
#define PALLAS_RV_INSTRUMENTATION_H

#include "pallas/rv/irspec/SpecMetadata.h"

#include <llvm/ADT/ArrayRef.h>
#include <llvm/Support/Error.h>

namespace pallas::instrumentation {

llvm::Expected<bool>
instrumentAnnotations(llvm::Module &module,
                      llvm::MutableArrayRef<irspec::AnnotationBlock> blocks);

}

#endif
