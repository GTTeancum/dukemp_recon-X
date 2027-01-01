#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "granny/array.h"
#include "granny/transform.h"
#include "granny/animation_affector.h"
static uint32_t checks,live,allocated,freed,affected;
static uintptr_t release_order[8];
static unsigned release_count;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u\n",checks);abort();}}
void*operator new(size_t n){void*p=malloc(n?n:1);if(!p)abort();++live;++allocated;return p;}
void*operator new[](size_t n){return operator new(n);}
void operator delete(void*p){if(p){ck(live>0&&release_count<8);release_order[release_count++]=(uintptr_t)p;--live;++freed;}free(p);}
void operator delete[](void*p){operator delete(p);}
void MemoryCopy(void*d,const void*s,uint32 n){if(n)memcpy(d,s,n);}
void MemorySet(void*d,uint8 b,uint32 n){if(n)memset(d,b,n);}
#define DUKEMP_XBOX 1
#ifndef DUKEMP_XBOX_GRANNY_RELEASE_INACTIVE_BINDING
#define DUKEMP_XBOX_GRANNY_RELEASE_INACTIVE_BINDING 0
#endif
struct bone{uint32 value;};
struct bone_binding{
 array<transform> Offsets;array<bone*> Bones;
 void ReleaseInactiveArrays();
};
