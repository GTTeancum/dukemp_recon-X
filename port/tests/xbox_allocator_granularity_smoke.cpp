#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
extern "C" int dlmallopt(int, int);
extern "C" int dlmalloc_trim(size_t);
extern "C" size_t dlmalloc_footprint(void);
extern "C" size_t dlmalloc_max_footprint(void);
extern "C" size_t dlmalloc_usable_size(void *);
#ifndef DUKEMP_ALLOCATOR_GRANULARITY
#error explicit diagnostic granularity required
#endif
static_assert(DUKEMP_ALLOCATOR_GRANULARITY==65536||DUKEMP_ALLOCATOR_GRANULARITY==16384,"A/B only");
enum { N=48, M_GRANULARITY=-2 };
struct sample_t{uint32_t footprint,pages;};
struct receipt_t{
    uint32_t magic,version,bytes,status,checks,failed,granularity,tune_result,
      allocations,reallocations,frees,readbacks,verified_bytes,live_requested,peak_requested,
      trim_live,trim_closed,max_footprint;
    sample_t before,full,holes,refill,grown,keeper,trimmed,closed,final_state,post;
};
extern "C" {
alignas(16) volatile receipt_t duke_allocator_granularity_fixture=
    {0x52474d44,1,sizeof(receipt_t),0,0,0,DUKEMP_ALLOCATOR_GRANULARITY,0,0,0,0,0,0,0,0,0,0,0,
      {0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}};
}
static volatile receipt_t &r=duke_allocator_granularity_fixture;
static bool check(bool v){++r.checks;if(!v)++r.failed;return v;}
static void finish(){
    r.max_footprint=(uint32_t)dlmalloc_max_footprint();
    __atomic_thread_fence(__ATOMIC_SEQ_CST);r.status=r.failed?2:1;
    for(;;)Sleep(1000);
}
static void require(bool v){if(!check(v))finish();}
static void sample(volatile sample_t &s){
    MM_STATISTICS m;memset(&m,0,sizeof(m));m.Length=sizeof(m);
    bool valid=NT_SUCCESS(MmQueryStatistics(&m))&&m.TotalPhysicalPages!=0&&m.AvailablePages<=m.TotalPhysicalPages;
    s.footprint=(uint32_t)dlmalloc_footprint();s.pages=valid?m.AvailablePages:UINT32_MAX;
    require(valid&&!(s.footprint&4095u));
}
struct block_t{void *p;uint32_t bytes,tag;};
static unsigned char pattern(uint32_t i,uint32_t tag){return (unsigned char)(i*17u+(i>>8)+tag*29u);}
static void fill(block_t &b){unsigned char *p=(unsigned char*)b.p;for(uint32_t i=0;i<b.bytes;++i)p[i]=pattern(i,b.tag);}
static void verify(const block_t &b,uint32_t bytes){
    require(b.p&&bytes<=b.bytes);
    const unsigned char *p=(const unsigned char*)b.p;bool ok=true;
    for(uint32_t i=0;i<bytes;++i)if(p[i]!=pattern(i,b.tag))ok=false;
    require(ok);++r.readbacks;r.verified_bytes+=bytes;
}
static void add_live(uint32_t n){r.live_requested+=n;if(r.live_requested>r.peak_requested)r.peak_requested=r.live_requested;}
static void allocate(block_t &b,uint32_t n,uint32_t tag,bool zero){
    require(!b.p&&n);
    void *p=zero?calloc(n,1):malloc(n);require(p!=0&&((uintptr_t)p&15u)==0);
    require(dlmalloc_usable_size(p)>=n);
    if(zero){const unsigned char *q=(const unsigned char*)p;bool allzero=true;
        for(uint32_t i=0;i<n;++i)if(q[i])allzero=false;
        require(allzero);++r.readbacks;r.verified_bytes+=n;}
    b={p,n,tag};++r.allocations;add_live(n);fill(b);
}
static void release(block_t &b){
    verify(b,b.bytes);free(b.p);++r.frees;r.live_requested-=b.bytes;b={0,0,0};
}
static void grow(block_t &b,uint32_t n,uint32_t newtag){
    verify(b,b.bytes);uint32_t old=b.bytes;require(n>old);
    void *p=realloc(b.p,n);require(p!=0&&((uintptr_t)p&15u)==0);
    require(dlmalloc_usable_size(p)>=n);
    b.p=p;b.bytes=n;verify(b,old);++r.reallocations;add_live(n-old);b.tag=newtag;fill(b);
}
int main(){
    // Same exact allocator object in both images. Only documented normal arena
    // granularity differs, before any test allocation or application worker.
    r.tune_result=(uint32_t)dlmallopt(M_GRANULARITY,DUKEMP_ALLOCATOR_GRANULARITY);
    require(r.tune_result==1);sample(r.before);
    block_t first={},blocks[N]={};
    allocate(first,4096,101,false);
    for(unsigned i=0;i<N;++i)allocate(blocks[i],(96u+32u*(i%3u))*1024u,i+1u,(i%5u)==0);
    sample(r.full);require(r.full.footprint>=r.before.footprint);
    for(unsigned i=1;i<N;i+=2)release(blocks[i]);
    sample(r.holes);
    for(unsigned i=1;i<N;i+=2)allocate(blocks[i],(48u+16u*((i/2u)%3u))*1024u+37u,i+201u,(i%5u)==1);
    sample(r.refill);
    for(unsigned i=0;i<N;i+=12)grow(blocks[i],blocks[i].bytes+20480u,i+401u);
    sample(r.grown);
    for(unsigned i=0;i<N;++i)release(blocks[i]);
    verify(first,first.bytes);require(r.live_requested==4096);sample(r.keeper);
    r.trim_live=(uint32_t)dlmalloc_trim(0);sample(r.trimmed);
    require(r.trim_live<=1&&r.trimmed.footprint<=r.keeper.footprint&&(!r.trim_live||r.trimmed.footprint<r.keeper.footprint));
    verify(first,first.bytes);release(first);require(r.live_requested==0&&r.frees==r.allocations);sample(r.closed);
    r.trim_closed=(uint32_t)dlmalloc_trim(0);sample(r.final_state);
    require(r.trim_closed<=1&&r.final_state.footprint<=r.closed.footprint&&(!r.trim_closed||r.final_state.footprint<r.closed.footprint));
    allocate(first,32768,601,true);release(first);require(!r.live_requested&&r.frees==r.allocations);sample(r.post);
    finish();return 0;
}
