// Positive source-shaped binding owners and actual matching Notify gate.
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <malloc.h>
#include "granny/array.h"
#include "granny/transform.h"
static uint32_t checks,live,allocated,freed;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u\n",checks);abort();}}
static void*last_allocation;
void*operator new(size_t n){void*p=malloc(n?n:1);if(!p)abort();++live;++allocated;last_allocation=p;return p;}
void*operator new[](size_t n){void*p=malloc(n?n:1);if(!p)abort();++live;++allocated;last_allocation=p;return p;}
void operator delete(void*p){if(p){ck(live>0);--live;++freed;}free(p);}
void operator delete[](void*p){if(p){ck(live>0);--live;++freed;}free(p);}
void MemoryCopy(void*d,const void*s,uint32 n){if(n)memcpy(d,s,n);}
void MemorySet(void*d,uint8 b,uint32 n){if(n)memset(d,b,n);}
static size_t port_block_size(void*p){ck(p!=0);return malloc_usable_size(p);}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_GRANNY_INACTIVE_BINDING_MEASURE 1
struct bone{uint32 value;};
struct bone_binding{
 array<transform> Offsets;array<bone*> Bones;
 bool MeasureOwnedArrays(uint32&count,uint32&offset_usable,uint32&bone_usable)const;
};
