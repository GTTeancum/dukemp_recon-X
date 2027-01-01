#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include "granny/growing_array.h"
#include "granny/owner_list.h"
static unsigned long long checks;
static void ck(bool yes){++checks;if(!yes){printf("HOLD %llu\n",checks);abort();}}
static unsigned live_skeletons,destroyed,created,forgotten,notified,queries;
static size_t port_block_size(void *p){++queries;return malloc_usable_size(p);}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
class controller;
struct bone {unsigned char bytes[300];};
struct skeleton {
 growing_array<bone> Bones;
 skeleton(unsigned n):Bones(1,bone()){Bones.SetCount(n);++live_skeletons;++created;}
 ~skeleton(){ck(live_skeletons>0);--live_skeletons;++destroyed;}
 void Forget(controller&,skeleton*){++forgotten;}
};
