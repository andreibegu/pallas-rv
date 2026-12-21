#include "pallas/rv/runtime.h"

#include <stdio.h>
#include <stdlib.h>

void pallas_rv_fail(const char *kind, const char *function, const char *file,
                    unsigned line, unsigned column) {
    fprintf(stderr, "%s:%u:%u: %s failed in function %s.\n", file, line, column,
            kind, function);
    abort();
}
