#ifndef PALLAS_RV_CONTRACT_CHECK_H
#define PALLAS_RV_CONTRACT_CHECK_H

#include "AnnotationSites.h"

namespace pallas::instrumentation {

void emitCheck(const AnnotationSite &site);

}

#endif
