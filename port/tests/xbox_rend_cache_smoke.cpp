#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#ifdef NXDK
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
extern "C" size_t dlmalloc_usable_size(void *);
#endif
#define P3_EXPORT
static unsigned int cache_size=0x40000;
static char *cache_buffer,*cache_next;
static bool cache_exceeded;
struct fixture_cvar_t {};
static fixture_cvar_t r_cache_stats;
static unsigned registered,requested,allocations,resizes;
static bool deny_alloc,deny_grow; // explicit host-only modeled failure cases
static void cvar_register_variable(fixture_cvar_t *,bool){++registered;}
static void message(const char *,...){} // detached synthetic fixture only
static struct { void (*own)(); bool (*left)(); void (*scene)(bool); void (*flush)(bool); } port_batches;
static void port_drawn(){if(port_batches.own)port_batches.own();}
static void *mem_sys_alloc(unsigned n){requested=n;++allocations;return deny_alloc?0:malloc(n);}
static void *mem_sys_realloc(void *p,unsigned n){requested=n;++resizes;return deny_grow?0:realloc(p,n);}
#include "../functions/rend_cache.cpp"
#ifdef DUKEMP_XBOX
static const unsigned banks=1;
#else
static const unsigned banks=2;
#endif
static unsigned backing(unsigned n){return banks==1?((n+7u)&~7u):n*2u;}
struct result_t { uint32_t magic,version,bytes,status,checks,failed,banks,req_init,usable_init,free_before,free_init,req_grow,usable_grow,free_grow,free_end,allocations,resizes; };
extern "C" { alignas(16) volatile result_t duke_render_cache_fixture={0x52434D44,1,sizeof(result_t),0,0,0,banks,0,0,0,0,0,0,0,0,0,0}; }
static unsigned pages(){
#ifdef NXDK
 MM_STATISTICS s;memset(&s,0,sizeof(s));s.Length=sizeof(s);return NT_SUCCESS(MmQueryStatistics(&s))?s.AvailablePages:UINT32_MAX;
#else
 return 0; // no host native-page claim
#endif
}
static unsigned usable(void *p){
#ifdef NXDK
 return (unsigned)dlmalloc_usable_size(p);
#else
 (void)p;return 0;
#endif
}
static void check(bool ok){++duke_render_cache_fixture.checks;if(!ok)++duke_render_cache_fixture.failed;}
static bool left_true(){return true;}
#ifdef NXDK
int main(){
#else
int main(int argc,char **argv){
#ifdef DUKEMP_XBOX
 if(argc>1 && !strcmp(argv[1],"--unexpected-async")){port_batches.left=left_true;rend_cache_init();return 99;}
 if(argc>1 && !strcmp(argv[1],"--fail-init")){deny_alloc=true;rend_cache_init();return 99;}
 if(argc>1 && !strcmp(argv[1],"--fail-grow")){rend_cache_init();rend_cache_alloc(cache_size);rend_cache_alloc(1);deny_grow=true;cache_reset();return 99;}
#endif
#endif
 volatile result_t &r=duke_render_cache_fixture;r.free_before=pages();rend_cache_init();r.free_init=pages();r.req_init=requested;r.usable_init=usable(cache_buffer);
 check(cache_buffer && requested==backing(0x40000) && registered==1 && allocations==1);
 char *p=(char*)rend_cache_alloc(1),*q=(char*)rend_cache_alloc(9);check(p==cache_buffer && q==p+8 && cache_next==p+24);p[0]='x';memset(q,'y',9);check(p[0]=='x' && q[8]=='y');
 cache_reset();p=(char*)rend_cache_alloc(0x40000);check(p==cache_buffer && cache_next==p+0x40000);p[0]='a';p[0x3ffff]='z';check(!rend_cache_alloc(1) && cache_exceeded);
 cache_reset();r.req_grow=requested;r.usable_grow=usable(cache_buffer);r.free_grow=pages();check(cache_size==0x60000 && requested==backing(cache_size) && resizes==1 && cache_next==cache_buffer && !cache_exceeded);check(cache_buffer[0]=='a' && cache_buffer[0x3ffff]=='z');
#ifndef DUKEMP_XBOX
 p=(char*)rend_cache_alloc(8);memset(p,9,8);port_batches.left=left_true;cache_reset();q=(char*)rend_cache_alloc(8);check(q==p+8 && p[0]==9);port_batches.left=0;cache_reset();check(rend_cache_alloc(8)==cache_buffer);
#endif
 free(cache_buffer);cache_buffer=cache_from=cache_next=0;r.free_end=pages();
 cache_size=31;rend_cache_init();check(requested==backing(31));p=(char*)rend_cache_alloc(31);check(p==cache_buffer && cache_next==p+32);p[30]='q';check(!rend_cache_alloc(1) && cache_exceeded);cache_reset();check(cache_size==46 && requested==backing(46));p=(char*)rend_cache_alloc(46);check(p==cache_buffer);p[45]='r';check(!rend_cache_alloc(1));free(cache_buffer);
#ifdef NXDK
 check(r.usable_init>=r.req_init && r.usable_grow>=r.req_grow && r.free_before!=UINT32_MAX && r.free_init!=UINT32_MAX && r.free_grow!=UINT32_MAX && r.free_end!=UINT32_MAX);
#endif
 r.allocations=allocations;r.resizes=resizes;__atomic_thread_fence(__ATOMIC_SEQ_CST);r.status=r.failed?2:1;printf("cache fixture banks=%u checks=%u failed=%u req=%u/%u\n",banks,r.checks,r.failed,r.req_init,r.req_grow);
#ifdef NXDK
 for(;;)Sleep(1000);
#else
 return r.failed?1:0;
#endif
}
