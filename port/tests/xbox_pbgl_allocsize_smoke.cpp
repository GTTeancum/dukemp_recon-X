// Ordinary public PBGL allocator-size query, no game data, pixels or audio.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <pbgl.h>
#include <hal/debug.h>
#include <stdint.h>
#include <string.h>

namespace {
constexpr unsigned N=6;
constexpr uint32_t sizes[N]={64u,256u,4095u,4096u,4097u,65536u};
struct row_t {
    uint32_t requested,base,allocation_bytes,pages_before,pages_after,
             release_before,release_after,valid;
};
struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold,
             initial_pages,all_allocated_pages,final_pages,total_pages;
    row_t rows[N];
};
static_assert(sizeof(receipt_t)==248,"receipt layout");
static_assert(sizeof(SIZE_T)==4&&sizeof(uintptr_t)==4,"native i386 ABI");
}
extern "C" {
alignas(16) volatile receipt_t duke_pbgl_allocsize_receipt={
    {0x454b5544,0x4f4c4c41,0x315a4953,0x54504352},1,sizeof(receipt_t),
    0,0,0,0,0,0,0,0,{}
};
}
namespace {
bool pages(uint32_t &free_pages,uint32_t &total) {
    MM_STATISTICS s;
    memset(&s,0,sizeof(s));s.Length=sizeof(s);
    if(!NT_SUCCESS(MmQueryStatistics(&s))||!s.TotalPhysicalPages||
       s.AvailablePages>s.TotalPhysicalPages)return false;
    free_pages=s.AvailablePages;total=s.TotalPhysicalPages;return true;
}
bool ck(bool yes) {
    auto &r=duke_pbgl_allocsize_receipt;
    if(yes){++r.checks;return true;}
    if(!r.hold)r.hold=r.checks+1;
    return false;
}
}
int main() {
    auto &r=duke_pbgl_allocsize_receipt;
    __atomic_store_n(&r.sequence,1,__ATOMIC_SEQ_CST);
    void *owned[N]={};
    uint32_t avail=0,total=0;
    bool ok=ck(pages(avail,total));
    if(ok){r.initial_pages=avail;r.total_pages=total;}
    for(unsigned i=0;ok&&i<N;++i){
        volatile row_t &row=r.rows[i];row.requested=sizes[i];
        const bool before=pages(avail,total);
        row.pages_before=before?avail:0;
        if(!before){ck(false);ok=false;break;}
        owned[i]=pbgl_alloc(sizes[i]);
        const uintptr_t addr=(uintptr_t)owned[i];row.base=(uint32_t)addr;
        if(!ck(owned[i]&&!(addr&15u))){ok=false;break;}
        // Query only the exact returned native allocation base, while owned.
        const SIZE_T got=MmQueryAllocationSize(owned[i]);
        row.allocation_bytes=(uint32_t)got;
        if(!ck(got>=sizes[i])){ok=false;break;}
        const bool after=pages(avail,total);
        row.pages_after=after?avail:0;
        if(!ck(after&&total==r.total_pages)){ok=false;break;}
        row.valid=1;r.all_allocated_pages=avail;
    }
    // Free each actual acquired object only once, even if a check failed.
    for(unsigned i=N;i>0;--i){
        unsigned n=i-1;if(!owned[n])continue;
        volatile row_t &row=r.rows[n];
        const bool before=pages(avail,total);row.release_before=before?avail:0;
        pbgl_free(owned[n]);owned[n]=nullptr;
        const bool after=pages(avail,total);row.release_after=after?avail:0;
        if(!ck(before&&after&&total==r.total_pages))ok=false;
    }
    const bool final=pages(avail,total);r.final_pages=final?avail:0;
    if(!ck(final&&total==r.total_pages))ok=false;
    r.status=ok?1:2;
    // Status1 means query/ownership observation completed; compare actual
    // query sizes and physical deltas, never assume page inflation.
    __atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);
    debugPrint("PBGL allocation size observation %s; checks %u hold %u\n",
               ok?"complete":"held",r.checks,r.hold);
    for(;;)Sleep(1000);
}
