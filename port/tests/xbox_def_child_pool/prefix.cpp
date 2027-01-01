// Positive child-pool shell owner shape, actual original def_obj lifecycle.
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <malloc.h>
static uint32_t checks,live,allocs,frees;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u\n",checks);abort();}}
void*operator new(size_t n){void*p=malloc(n?n:1);if(!p)abort();++live;++allocs;return p;}
void operator delete(void*p){if(p){ck(live>0);--live;++frees;}free(p);}
static size_t port_block_size(void*p){ck(p!=0);return malloc_usable_size(p);}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_DEF_CHILD_POOL_MEASURE 1
struct bmem_manager {};
struct fixture_list {void init_mm(bmem_manager*){}};
struct def_obj_t;
struct def_pool_t {
 int count,list;def_obj_t*parent;
 unsigned char storage[224-2*sizeof(int)-sizeof(void*)];
 def_pool_t(def_obj_t*p):count(0),list(0),parent(p){}
 int get_count(){return list;}
 void clear(){count=list=0;}
};
struct def_obj_t {
 fixture_list bases,entries;int locks;def_pool_t*pool,*children;
 def_obj_t(bmem_manager*,bmem_manager*);
 ~def_obj_t();def_pool_t*get_children();
 void clear(){children->clear();}
};
