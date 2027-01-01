// Real original dstring class/methods; synthetic ordinary text only.
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <malloc.h>
#define P3_API
#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_DSTRING_OWNER_MEASURE 1
static uint32_t checks,allocs,frees;
static void ck(bool v){++checks;if(!v){fprintf(stderr,"HOLD %u\n",checks);abort();}}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
static size_t port_block_size(void*p){return malloc_usable_size(p);}
static void*v_mempcpy(void*d,const void*s,unsigned n){if(n)memcpy(d,s,n);return (char*)d+n;}
static void *mem_sys_alloc(unsigned);
static void mem_sys_free(void*);
