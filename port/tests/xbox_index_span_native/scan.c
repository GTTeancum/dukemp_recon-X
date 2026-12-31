// Exact shared span entry; compiled independently as original C O0 or C++ O2.
#include "xbox_gl1_index_span.h"
#ifndef DUKE_SCAN_ENTRY
#error "explicit fixture entry required"
#endif
#ifdef __cplusplus
extern "C" {
#endif
int DUKE_SCAN_ENTRY(const void *p,uint32_t n,duke_gl1_index_span_t *out)
{
    return duke_gl1_index_span(p,n,out);
}
#ifdef __cplusplus
}
#endif
