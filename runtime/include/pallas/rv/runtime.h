#ifndef PALLAS_RV_RUNTIME_H
#define PALLAS_RV_RUNTIME_H

#ifdef __cplusplus
extern "C" {
#endif

void pallas_rv_fail(const char *kind, const char *function, const char *file,
                    unsigned line, unsigned column);

#ifdef __cplusplus
}
#endif

#endif
