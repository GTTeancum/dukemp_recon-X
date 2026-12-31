#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#ifdef NXDK
#include <windows.h>
#endif
#ifndef TEST_FIXED
#define TEST_FIXED 0
#endif
struct skmod_anim_t { unsigned token; };
class def_obj_t;
static unsigned checks,closes,live;
static size_t requested,slack;
extern "C" { volatile uint32_t anim_group_fixture_receipt[12]={0x454b5544,0x50475241,1,48,TEST_FIXED,0,0,0,0,0,0,0}; }
static void ck(bool ok,unsigned line){++checks;if(!ok){anim_group_fixture_receipt[5]=2;anim_group_fixture_receipt[6]=checks;anim_group_fixture_receipt[11]=line;
#ifdef NXDK
for(;;)Sleep(1000);
#else
abort();
#endif
}}
#define CK(x) ck(!!(x),__LINE__)
struct owner_t{void *p;size_t n;};static owner_t owners[256];
static void *mem_sys_alloc(size_t n){CK(n>0);unsigned i=0;while(i<256&&owners[i].p)++i;CK(i<256);void *p=malloc(n);CK(p);owners[i].p=p;owners[i].n=n;++live;return p;}
static size_t owner_size(void *p){for(unsigned i=0;i<256;++i)if(p&&owners[i].p==p)return owners[i].n;CK(false);return 0;}
static void mem_sys_free(void *p){if(!p)return;for(unsigned i=0;i<256;++i)if(owners[i].p==p){owners[i].p=0;owners[i].n=0;CK(live);--live;free(p);return;}CK(false);}
static skmod_anim_t handles[256];
static bool skmod_unload_animation(skmod_anim_t *a){CK(a&&a->token>0);a->token=0;++closes;return true;}
