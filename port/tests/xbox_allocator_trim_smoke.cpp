#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
extern "C" size_t dlmalloc_footprint(void);
extern "C" size_t dlmalloc_max_footprint(void);
extern "C" size_t dlmalloc_usable_size(void *);
extern "C" int dlmalloc_trim(size_t);
enum { N=48, KEEP=N/2 };
struct sample_t { uint32_t footprint,pages; };
struct receipt_t {
    uint32_t magic,version,bytes,status,checks,failed,mode,allocations,requested,live_bytes;
    sample_t before,peak,freed,trimmed,closed,final_state;
    uint32_t trim_live,trim_closed,max_footprint,keeper_usable;
};
extern "C" {
alignas(16) volatile receipt_t duke_allocator_trim_fixture =
    {0x544d4d44,1,sizeof(receipt_t),0,0,0,0,0,0,0,{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},0,0,0,0};
}
static void check(bool b){++duke_allocator_trim_fixture.checks;if(!b)++duke_allocator_trim_fixture.failed;}
static unsigned free_pages(){
    MM_STATISTICS s;memset(&s,0,sizeof(s));s.Length=sizeof(s);
    return NT_SUCCESS(MmQueryStatistics(&s))?s.AvailablePages:UINT32_MAX;
}
static void sample(volatile sample_t &s){s.footprint=(uint32_t)dlmalloc_footprint();s.pages=free_pages();check(s.pages!=UINT32_MAX);}
static void fill(void *p,unsigned n,unsigned tag){
    unsigned char *b=(unsigned char*)p;
    for(unsigned i=0;i<n;++i)b[i]=(unsigned char)(i*17u+(i>>8)+tag*29u);
}
static bool good(const void *p,unsigned n,unsigned tag){
    const unsigned char *b=(const unsigned char*)p;
    for(unsigned i=0;i<n;++i)if(b[i]!=(unsigned char)(i*17u+(i>>8)+tag*29u))return false;
    return true;
}
static void stop(){
    volatile receipt_t &r=duke_allocator_trim_fixture;
    r.max_footprint=(uint32_t)dlmalloc_max_footprint();__atomic_thread_fence(__ATOMIC_SEQ_CST);r.status=r.failed?2:1;
    printf("trim mode=%u checks=%u failed=%u footprint=%u/%u/%u/%u/%u/%u pages=%u/%u/%u/%u/%u/%u result=%u/%u\n",
           r.mode,r.checks,r.failed,r.before.footprint,r.peak.footprint,r.freed.footprint,r.trimmed.footprint,r.closed.footprint,r.final_state.footprint,
           r.before.pages,r.peak.pages,r.freed.pages,r.trimmed.pages,r.closed.pages,r.final_state.pages,r.trim_live,r.trim_closed);
    for(;;)Sleep(1000);
}
int main(){
    volatile receipt_t &r=duke_allocator_trim_fixture;
#ifdef DUKEMP_TRIM_DIAG
    r.mode=1;
#endif
    void *blocks[N]={};unsigned sizes[N]={};sample(r.before);
    void *small=malloc(4096);check(small&&((uintptr_t)small&15u)==0);
    if(!small){stop();return 1;}fill(small,4096,101);++r.allocations;r.requested+=4096;
    for(unsigned i=0;i<N;++i){
        sizes[i]=(96u+32u*(i%3))*1024u;blocks[i]=malloc(sizes[i]);check(blocks[i]&&((uintptr_t)blocks[i]&15u)==0);
        if(!blocks[i]){for(unsigned j=0;j<i;++j)free(blocks[j]);free(small);stop();return 1;}
        check(dlmalloc_usable_size(blocks[i])>=sizes[i]);fill(blocks[i],sizes[i],i+1);++r.allocations;r.requested+=sizes[i];
    }
    sample(r.peak);check(r.peak.footprint>=r.before.footprint);
#if defined(DUKEMP_TRIM_EARLY_KEEPER)
    for(unsigned i=0;i<N;++i){check(good(blocks[i],sizes[i],i+1));free(blocks[i]);blocks[i]=0;}
    r.live_bytes=4096;r.keeper_usable=(uint32_t)dlmalloc_usable_size(small);sample(r.freed);
#else
    for(unsigned i=0;i<N;++i){check(good(blocks[i],sizes[i],i+1));if(i!=KEEP){free(blocks[i]);blocks[i]=0;}}
    r.live_bytes=4096+sizes[KEEP];r.keeper_usable=(uint32_t)dlmalloc_usable_size(blocks[KEEP]);sample(r.freed);
#endif
#ifdef DUKEMP_TRIM_DIAG
    r.trim_live=(unsigned)dlmalloc_trim(0);
#endif
    sample(r.trimmed);check(r.trimmed.footprint<=r.freed.footprint);
#ifdef DUKEMP_TRIM_DIAG
    check(r.trim_live<=1 && (!r.trim_live || r.trimmed.footprint<r.freed.footprint));
#else
    check(r.trimmed.footprint==r.freed.footprint);
#endif
#if defined(DUKEMP_TRIM_EARLY_KEEPER)
    check(good(small,4096,101));
#else
    check(good(small,4096,101)&&good(blocks[KEEP],sizes[KEEP],KEEP+1));
#endif
    void *grown=realloc(small,8192);check(grown&&((uintptr_t)grown&15u)==0);
    if(grown){check(good(grown,4096,101));small=grown;fill(small,8192,102);check(good(small,8192,102));}
    free(small);free(blocks[KEEP]);blocks[KEEP]=0;sample(r.closed);
#ifdef DUKEMP_TRIM_DIAG
    r.trim_closed=(unsigned)dlmalloc_trim(0);
#endif
    sample(r.final_state);check(r.final_state.footprint<=r.closed.footprint);
#ifdef DUKEMP_TRIM_DIAG
    check(r.trim_closed<=1 && (!r.trim_closed || r.final_state.footprint<r.closed.footprint));
#else
    check(r.final_state.footprint==r.closed.footprint);
#endif
    void *post=malloc(32768);check(post&&((uintptr_t)post&15u)==0);
    if(post){fill(post,32768,103);check(good(post,32768,103));free(post);}stop();return 0;
}
