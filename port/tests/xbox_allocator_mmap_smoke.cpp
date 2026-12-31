// Detached NXDK ordinary allocator threshold A/B, no game or file data.
// Exact same default allocator object; only startup public mallopt opt-in differs.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
extern "C" size_t dlmalloc_footprint(void);
extern "C" size_t dlmalloc_usable_size(void *);
extern "C" int dlmalloc_trim(size_t);
extern "C" int dlmallopt(int,int);
struct Mall {
    size_t arena,ordblks,smblks,hblks,hblkhd,usmblks,fsmblks,uordblks,fordblks,keepcost;
};
extern "C" Mall dlmallinfo(void);
static_assert(sizeof(Mall)==40,"native allocator snapshot ABI");

#ifndef DUKEMP_MMAP_THRESHOLD
#define DUKEMP_MMAP_THRESHOLD 0
#endif
static_assert(DUKEMP_MMAP_THRESHOLD==0||DUKEMP_MMAP_THRESHOLD==131072,"only default or 128KiB");
enum { N=48, STATES=11, M_MMAP_THRESHOLD=-3 };
struct Sample {
    uint32_t footprint,pages,total,committed,arena,mapped,used,free,top,free_chunks,valid;
};
struct Receipt {
    uint32_t magic[4],version,size,seq,status,checks,hold,threshold,tune;
    uint32_t allocs,reallocs,frees,live,peak_requested,live_requested,verified_bytes,verifies;
    uint32_t allocated_requested,trim_live,trim_second,trim_closed,states;
    Sample samples[STATES];
};
static_assert(sizeof(Receipt)==584,"threshold fixture receipt");
extern "C" {alignas(16) volatile Receipt duke_allocator_mmap_fixture={{0x454b5544,0x50414d4d,0x31545243,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt&r=duke_allocator_mmap_fixture;
struct Owner {unsigned char*p;unsigned n,tag;};
static Owner keep[N+1],temp[N];
static bool ck(bool q){++r.checks;if(!q&&!r.hold)r.hold=r.checks;return q;}
static unsigned char pattern(unsigned i,unsigned tag){return (unsigned char)(17u*i+(i>>8)+29u*tag+(i^tag)*3u);}
static bool verify(const Owner&o){
    if(!ck(o.p&&o.n&&(uintptr_t(o.p)&15u)==0&&dlmalloc_usable_size(o.p)>=o.n))return false;
    bool same=true;
    for(unsigned i=0;i<o.n;++i)if(o.p[i]!=pattern(i,o.tag)){same=false;break;}
    ++r.verifies;if(same)r.verified_bytes+=o.n;
    return ck(same);
}
static void fill(Owner&o){for(unsigned i=0;i<o.n;++i)o.p[i]=pattern(i,o.tag);}
static bool make(Owner&o,unsigned n,unsigned tag){
    if(!ck(!o.p&&!o.n&&n))return false;
    o.p=(unsigned char*)malloc(n);
    if(!ck(o.p!=nullptr))return false;
    o.n=n;o.tag=tag;++r.allocs;++r.live;r.live_requested+=n;r.allocated_requested+=n;
    if(r.live_requested>r.peak_requested)r.peak_requested=r.live_requested;
    if(!ck((uintptr_t(o.p)&15u)==0&&dlmalloc_usable_size(o.p)>=n))return false;
    fill(o);return verify(o);
}
static bool resize(Owner&o,unsigned n,unsigned tag){
    if(!verify(o)||!ck(n&&n!=o.n))return false;
    const unsigned old=o.n;
    unsigned char *p=(unsigned char*)realloc(o.p,n);
    if(!ck(p!=nullptr))return false;
    o.p=p;
    o.n=n;++r.reallocs;r.live_requested-=old;r.live_requested+=n;
    r.allocated_requested+=n;
    if(r.live_requested>r.peak_requested)r.peak_requested=r.live_requested;
    if(!ck((uintptr_t(p)&15u)==0&&dlmalloc_usable_size(p)>=n))return false;
    const unsigned common=old<n?old:n;
    bool same=true;
    for(unsigned i=0;i<common;++i)if(p[i]!=pattern(i,o.tag)){same=false;break;}
    ++r.verifies;if(same)r.verified_bytes+=common;if(!ck(same))return false;
    o.tag=tag;fill(o);return verify(o);
}
static void retire(Owner&o){
    if(!o.p)return;
    free(o.p);
    ++r.frees;--r.live;r.live_requested-=o.n;o={};
}
static bool drop(Owner&o){if(!verify(o))return false;retire(o);return true;}
static bool sample(unsigned index){
    if(!ck(index==r.states&&index<STATES))return false;
    MM_STATISTICS m={};m.Length=sizeof(m);
    if(!ck(NT_SUCCESS(MmQueryStatistics(&m))&&m.TotalPhysicalPages&&m.AvailablePages<=m.TotalPhysicalPages))return false;
    const size_t before=dlmalloc_footprint();const Mall h=dlmallinfo();const size_t after=dlmalloc_footprint();
    auto&v=r.samples[index];
    v.footprint=(uint32_t)after;v.pages=m.AvailablePages;v.total=m.TotalPhysicalPages;v.committed=m.VirtualMemoryBytesCommitted;
    v.arena=(uint32_t)h.arena;v.mapped=(uint32_t)h.hblkhd;v.used=(uint32_t)h.uordblks;v.free=(uint32_t)h.fordblks;
    v.top=(uint32_t)h.keepcost;v.free_chunks=(uint32_t)h.ordblks;
    v.valid=before==after&&((uint64_t)h.arena+h.hblkhd)==after&&((uint64_t)h.uordblks+h.fordblks)==after&&h.usmblks>=after&&h.keepcost<=h.fordblks;
    ++r.states;return ck(v.valid==1&&(!index||v.total==r.samples[0].total));
}
static bool trim(unsigned following,volatile uint32_t&result){
    const size_t before=dlmalloc_footprint();
    const int t=dlmalloc_trim(0);
    const size_t after=dlmalloc_footprint();
    result=(uint32_t)t;
    if(!ck((t==0||t==1)&&after<=before&&((t==1)==(after<before))))return false;
    return sample(following);
}
static bool all_keep(){for(auto&o:keep)if(!verify(o))return false;return true;}
static bool all_temp(){for(auto&o:temp)if(!verify(o))return false;return true;}
static unsigned temp_size(unsigned i){return (96u+32u*(i%3))*1024u;}
static bool run(){
    r.threshold=DUKEMP_MMAP_THRESHOLD;
#if DUKEMP_MMAP_THRESHOLD
    r.tune=(uint32_t)dlmallopt(M_MMAP_THRESHOLD,DUKEMP_MMAP_THRESHOLD);
    if(!ck(r.tune==1))return false;
#else
    if(!ck(r.tune==0))return false;
#endif
    if(!sample(0)||!make(keep[N],4096,1))return false;
    for(unsigned i=0;i<N;++i){
        if(!make(temp[i],temp_size(i),100+i)||!make(keep[i],2048u+1024u*(i%7),200+i))return false;
    }
    if(!all_keep()||!all_temp()||!sample(1))return false; // full
    for(unsigned i=0;i<N;i+=2)if(!drop(temp[i]))return false;
    if(!all_keep()||!sample(2))return false; // holes, small keepers remain
    for(unsigned i=0;i<N;i+=2)if(!make(temp[i],temp_size((i+1)%N),300+i))return false;
    if(!all_keep()||!all_temp()||!sample(3))return false; // refill
    if(!resize(temp[0],192u*1024u,401)||!resize(temp[1],64u*1024u,402)||
       !resize(temp[2],224u*1024u,403)||!resize(keep[0],8192,404))return false;
    if(!all_keep()||!all_temp()||!sample(4))return false; // grow/shrink and exact prefix
    for(unsigned i=0;i<N;++i)if(!drop(temp[i]))return false;
    if(!all_keep()||!sample(5)||!trim(6,r.trim_live)||!all_keep())return false; // keepers
    for(unsigned i=0;i<N;++i)if(!make(temp[i],temp_size(i),500+i))return false;
    if(!all_keep()||!all_temp()||!sample(7))return false; // reuse/regrowth
    for(unsigned i=0;i<N;++i)if(!drop(temp[i]))return false;
    if(!all_keep()||!sample(8)||!trim(9,r.trim_second)||!all_keep())return false;
    for(auto&o:keep)if(!drop(o))return false;
    if(!ck(!r.live&&!r.live_requested&&r.allocs==r.frees&&r.reallocs==4))return false;
    if(!trim(10,r.trim_closed))return false;
    return ck(r.samples[10].footprint<=r.samples[9].footprint&&r.states==STATES);
}
int main(){
    r.status=3;__atomic_store_n(&r.seq,1,__ATOMIC_RELEASE);
    const bool ok=run();
    if(!ok){for(auto&o:temp)retire(o);for(auto&o:keep)retire(o);}
    r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
