#ifndef PALLAS_RV_PREDICATE_H
#define PALLAS_RV_PREDICATE_H

#include "AnnotationSites.h"

namespace pallas::instrumentation {

llvm::Error preparePredicates(llvm::ArrayRef<AnnotationSite> sites);

}

#endif
