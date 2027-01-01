#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(DUKEMP_XBOX)
#include <windows.h>
extern "C" size_t dlmalloc_usable_size(void*);
size_t port_block_size(void*p){return dlmalloc_usable_size(p);}
#else
#include <malloc.h>
size_t port_block_size(void*p){return malloc_usable_size(p);}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
#endif
static int hash_bits[7]={4,6,8,10,12,14,16};
struct hash_fixture_receipt_t{
 uint32_t magic[4],version,size,sequence,status,hold,checks,actual_allocs,actual_frees,events,
   live,empty,peak_usable,peak_empty_usable;
};
static_assert(sizeof(hash_fixture_receipt_t)==68,"fixture receipt");
extern "C" {alignas(16) volatile hash_fixture_receipt_t duke_hash_fixture_receipt={
 {0x454b5544,0x48534148,0x31545354,0x54504352},1,sizeof(hash_fixture_receipt_t)
};}
static unsigned checks,actual_allocs,actual_frees;
static void ck(bool b){++checks;if(!b){
 duke_hash_fixture_receipt.sequence=1;duke_hash_fixture_receipt.status=2;duke_hash_fixture_receipt.hold=checks;
 duke_hash_fixture_receipt.checks=checks;duke_hash_fixture_receipt.actual_allocs=actual_allocs;duke_hash_fixture_receipt.actual_frees=actual_frees;
 __atomic_store_n(&duke_hash_fixture_receipt.sequence,2u,__ATOMIC_RELEASE);
#if defined(DUKEMP_XBOX)
 for(;;)Sleep(1000);
#else
 fprintf(stderr,"HOLD %u\n",checks);abort();
#endif
}}
#include "xbox_hash_table_measure.inc"

struct test_owner {void *base;int level;unsigned kind,keys,requested,usable;};
struct expected {
 hash_measure_bin_t bin[2][7];
 uint32_t grows[2],destructs[2],clears[2],dtor_clears[2],last_removes[2],reuses[2],
   live,req,use,empty,ereq,euse,peak,epeak,depth,events;
};
static expected e;
static hash_measure_snapshot capture(test_owner &o){
 hash_measure_snapshot s={};duke_hash_measure_capture(&s,&o,o.base,o.level,o.keys,o.keys,o.kind);
 ck(s.valid&&s.owner==&o&&s.base==o.base&&s.level==o.level&&s.keys==o.keys&&s.values==o.keys&&s.kind==o.kind);
 ck(s.requested==o.requested&&s.usable==o.usable);return s;
}
static void check_totals(){
 volatile auto&r=duke_xbox_hash_measure_receipt;
 ck(!(r.sequence&1)&&r.status==1&&!r.invalid&&r.owner_thread==(uint32_t)GetCurrentThreadId()&&r.events==e.events);
 ck(r.live==e.live&&r.requested==e.req&&r.usable==e.use&&r.empty==e.empty&&r.empty_requested==e.ereq&&r.empty_usable==e.euse);
 ck(r.peak_usable==e.peak&&r.peak_empty_usable==e.epeak&&r.dtor_depth==e.depth&&r.kinds==2&&r.levels==7);
 for(unsigned k=0;k<2;++k){
  ck(r.grows[k]==e.grows[k]&&r.destructs[k]==e.destructs[k]&&r.clears[k]==e.clears[k]&&r.dtor_clears[k]==e.dtor_clears[k]&&r.last_removes[k]==e.last_removes[k]&&r.reuses[k]==e.reuses[k]);
  for(unsigned i=0;i<7;++i){
   const volatile uint32_t *a=(const volatile uint32_t*)&r.bin[k][i];
   const uint32_t *b=(const uint32_t*)&e.bin[k][i];
   for(unsigned n=0;n<13;++n)ck(a[n]==b[n]);
  }
 }
}
static void expect_add(test_owner&o){
 auto&b=e.bin[o.kind][o.level];++b.live;++b.allocs;b.requested+=o.requested;b.usable+=o.usable;
 ++e.live;e.req+=o.requested;e.use+=o.usable;
 if(b.usable>b.peak_usable)b.peak_usable=b.usable;
 if(e.use>e.peak)e.peak=e.use;
}
static void expect_empty(test_owner&o){
 auto&b=e.bin[o.kind][o.level];++b.empty;++b.emptied;b.empty_requested+=o.requested;b.empty_usable+=o.usable;
 ++e.empty;e.ereq+=o.requested;e.euse+=o.usable;
 if(b.empty_usable>b.peak_empty_usable)b.peak_empty_usable=b.empty_usable;
 if(e.euse>e.epeak)e.epeak=e.euse;
}
static void expect_drop_empty(test_owner&o,bool reuse){
 auto&b=e.bin[o.kind][o.level];--b.empty;b.empty_requested-=o.requested;b.empty_usable-=o.usable;
 --e.empty;e.ereq-=o.requested;e.euse-=o.usable;
 if(reuse)++b.reused;else ++b.empty_freed;
}
static void expect_drop(test_owner&o,bool empty){
 auto&b=e.bin[o.kind][o.level];if(empty)expect_drop_empty(o,false);
 --b.live;++b.frees;b.requested-=o.requested;b.usable-=o.usable;
 --e.live;e.req-=o.requested;e.use-=o.usable;
}
// Only synthetic table allocations/lifetimes. No key or bucket bytes exist
// in this fixture and no source hash algorithm or game asset is invoked.
static void grow(test_owner&o){
 auto old=capture(o);
 if(o.base){ck(o.keys>0);expect_drop(o,false);free(o.base);++actual_frees;}
 ++o.level;ck(o.level>=0&&o.level<7);
 o.requested=(1u<<hash_bits[o.level])*sizeof(void*);
 o.base=malloc(o.requested);ck(o.base!=0);++actual_allocs;
 o.usable=(uint32_t)port_block_size(o.base);expect_add(o);
 auto next=capture(o);duke_hash_measure_grow(&old,&next);++e.grows[o.kind];++e.events;check_totals();
}
static void put_first(test_owner&o){
 ck(o.keys==0);if(!o.base){grow(o);o.keys=1;return;}
 auto old=capture(o);o.keys=1;duke_hash_measure_reuse(&old,o.base,o.level,1,1);
 expect_drop_empty(o,true);++e.reuses[o.kind];++e.events;check_totals();
}
static void clear(test_owner&o,bool dtor=false){
 auto old=capture(o);if(!dtor&&o.base&&o.keys)expect_empty(o);
 o.keys=0;duke_hash_measure_empty(&old,o.base,o.level,0,0,0);
 if(dtor)++e.dtor_clears[o.kind];else ++e.clears[o.kind];++e.events;check_totals();
}
static void last_remove(test_owner&o){
 ck(o.base&&o.keys==1);auto old=capture(o);expect_empty(o);o.keys=0;
 duke_hash_measure_empty(&old,o.base,o.level,0,0,1);++e.last_removes[o.kind];++e.events;check_totals();
}
static hash_measure_snapshot begin_destroy(test_owner&o){
 auto old=capture(o);duke_hash_measure_dtor_begin(&old);++e.depth;return old;
}
static void finish_destroy(test_owner&o,const hash_measure_snapshot&old){
 if(o.base){expect_drop(o,!old.keys);free(o.base);++actual_frees;o.base=0;}
 --e.depth;duke_hash_measure_dtor_end(&old,o.base,0,0);++e.destructs[o.kind];++e.events;check_totals();
}
static void destroy(test_owner&o){auto old=begin_destroy(o);clear(o,true);finish_destroy(o,old);}
int main(){
 ck(duke_xbox_hash_measure_receipt.size==864&&!duke_xbox_hash_measure_receipt.sequence);
 test_owner owners[2][7]={};
 for(unsigned k=0;k<2;++k)for(unsigned i=0;i<7;++i){
  auto&o=owners[k][i];o.kind=k;o.level=-1;put_first(o);
  for(unsigned l=0;l<i;++l)grow(o);
  if(i%4==0){clear(o);clear(o);put_first(o);}
  else if(i%4==1)last_remove(o);
  else if(i%4==2)clear(o);
 }
 ck(e.live==14&&e.empty==8);
 for(unsigned k=0;k<2;++k)for(int i=6;i>=0;--i)destroy(owners[k][i]);
 test_owner a={0,-1,0},b={0,-1,1},never={0,-1,0};
 put_first(a);put_first(b);clear(b);
 auto oldest=begin_destroy(a);destroy(b);clear(a,true);finish_destroy(a,oldest);destroy(never);
 ck(!e.live&&!e.empty&&!e.req&&!e.use&&!e.ereq&&!e.euse&&actual_allocs==actual_frees&&actual_allocs==58);
 duke_hash_fixture_receipt.sequence=1;duke_hash_fixture_receipt.status=1;duke_hash_fixture_receipt.checks=checks;
 duke_hash_fixture_receipt.actual_allocs=actual_allocs;duke_hash_fixture_receipt.actual_frees=actual_frees;duke_hash_fixture_receipt.events=e.events;
 duke_hash_fixture_receipt.live=e.live;duke_hash_fixture_receipt.empty=e.empty;duke_hash_fixture_receipt.peak_usable=e.peak;duke_hash_fixture_receipt.peak_empty_usable=e.epeak;
 __atomic_store_n(&duke_hash_fixture_receipt.sequence,2u,__ATOMIC_RELEASE);
#if defined(DUKEMP_XBOX)
 for(;;)Sleep(1000);
#else
 printf("PASS hash table owner %u checks, %u actual allocations/%u frees, events %u, peak usable %u, empty peak %u\n",checks,actual_allocs,actual_frees,e.events,e.peak,e.epeak);
#endif
}
