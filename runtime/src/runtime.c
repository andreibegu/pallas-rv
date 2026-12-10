#include "pallas/rv/runtime.h"

#include <stdio.h>
#include <stdlib.h>

void pallas_rv_fail(const char *clause) {
    fprintf(stderr, "Runtime verification failed: %s\n", clause);
    abort();
}

void pallas_rv_trace(const char *kind, const char *function, const char *file,
                     unsigned line, unsigned column) {
    fprintf(stderr, "pallas-rv: %s in %s (%s:%u:%u)\n", kind, function, file,
            line, column);
}
