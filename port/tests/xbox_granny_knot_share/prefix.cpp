// Detached source-shaped exact numeric knot ownership and evaluator parity.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include "granny/array.h"
#include "granny/change_basis.h"
#include "granny/transform.h"
static uint64_t checks,samples,components,bases;
static unsigned live,arr_alloc,arr_free,scalar_alloc,scalar_free,aux_allow=1;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %llu samples=%llu bases=%llu\n",(unsigned long long)checks,(unsigned long long)samples,(unsigned long long)bases);abort();}}
void *operator new(size_t n){void*p=malloc(n?n:1);if(!p)abort();++live;++scalar_alloc;return p;}
void *operator new[](size_t n){void*p=malloc(n?n:1);if(!p)abort();++live;++arr_alloc;return p;}
void operator delete(void*p){if(p){ck(live>0);--live;++scalar_free;}free(p);}
void operator delete[](void*p){if(p){ck(live>0);--live;++arr_free;}free(p);}
void MemoryCopy(void*d,const void*s,uint32 n){if(n)memcpy(d,s,n);}
void MemorySet(void*d,uint8 b,uint32 n){if(n)memset(d,b,n);}
static size_t port_block_size(void*p){ck(p!=0);return malloc_usable_size(p);}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_GRANNY_SPLINE_COMPACT_ENDPOINTS 1
#define DUKEMP_XBOX_GRANNY_SPLINE_COMPACT_ROTATIONS 1
#define DUKEMP_XBOX_GRANNY_KNOT_SHARE 1
#define DUKEMP_XBOX_KNOT_SHARE_HOST_FIXTURE 1
