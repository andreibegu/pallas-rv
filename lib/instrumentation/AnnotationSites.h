#ifndef PALLAS_RV_ANNOTATION_SITES_H
#define PALLAS_RV_ANNOTATION_SITES_H

#include "pallas/rv/irspec/SpecMetadata.h"

#include <llvm/ADT/ArrayRef.h>

namespace pallas::instrumentation {
struct AnnotationSite {
    const irspec::AnnotationBlock *block;
    const irspec::Clause *clause;
    llvm::Instruction *before;
};

llvm::Expected<std::vector<AnnotationSite>>
findAnnotationSites(llvm::ArrayRef<irspec::AnnotationBlock> blocks);
}

#endif
