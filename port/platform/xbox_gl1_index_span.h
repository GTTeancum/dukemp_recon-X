#ifndef DUKEMP_XBOX_GL1_INDEX_SPAN_H
#define DUKEMP_XBOX_GL1_INDEX_SPAN_H
#include <stdint.h>
#if defined(DUKEMP_XBOX_GL1_INDEX_SPAN_PACKED) && DUKEMP_XBOX_GL1_INDEX_SPAN_PACKED
#include "xbox_gl1_index_packed.h"
#endif
typedef struct duke_gl1_index_span_t { uint32_t first,count; } duke_gl1_index_span_t;
static inline uint32_t duke_gl1_index16(const unsigned char *p,uint32_t i) {
    return (uint32_t)p[i*2u]|((uint32_t)p[i*2u+1u]<<8);
}
static inline int duke_gl1_index_span(const void *indices,uint32_t n,duke_gl1_index_span_t *out) {
    if(!indices||!out||!n||n>262144u||(uintptr_t)indices>UINTPTR_MAX-(uintptr_t)(2u*n))return 0;
    const unsigned char *p=(const unsigned char*)indices;
    uint32_t lo=65535u,hi=0;
#if defined(DUKEMP_XBOX_GL1_INDEX_SPAN_PACKED) && DUKEMP_XBOX_GL1_INDEX_SPAN_PACKED
    uint32_t i=0;
    if(n>=32u){i=n&~3u;if(!duke_gl1_index_span_packed4(p,i,&lo,&hi))return 0;}
    for(;i<n;++i){uint32_t v=duke_gl1_index16(p,i);if(v<lo)lo=v;if(v>hi)hi=v;}
#else
    for(uint32_t i=0;i<n;++i){uint32_t v=duke_gl1_index16(p,i);if(v<lo)lo=v;if(v>hi)hi=v;}
#endif
    out->first=lo;out->count=hi-lo+1u;return 1;
}
#endif
