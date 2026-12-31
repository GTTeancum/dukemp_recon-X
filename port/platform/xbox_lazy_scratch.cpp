#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <string.h>
#include "xbox_lazy_scratch.h"
namespace {
constexpr uint32_t page=4096,tag=0x48544353;
struct Owner{uint32_t tag,capacity,committed,reserved;char *base;};
static_assert(sizeof(Owner)<page,"scratch metadata page");
struct Receipt{uint32_t magic[4],version,size,sequence,status,creates,releases,owners,growths,committed,reserved,max_end,capacity,free_before,free_after;};
static_assert(sizeof(Receipt)==72,"scratch receipt ABI");
uint32_t seq,lockword;
uint32_t pages(){MM_STATISTICS s={};s.Length=sizeof(s);return NT_SUCCESS(MmQueryStatistics(&s))?s.AvailablePages:UINT32_MAX;}
uint32_t round_page(uint32_t n){return (n+page-1u)&~(page-1u);}
// Only this owner's trusted live base may be used by its original renderer.
Owner *owner(char *base){if(!base||((uintptr_t)base&(page-1)))return nullptr;auto*m=(Owner*)(base-page);return m->tag==tag&&m->base==base?m:nullptr;}
}
extern "C" {alignas(16) volatile Receipt duke_xbox_lazy_scratch_receipt={{0x454b5544,0x54435253,0x314c4758,0x54504352},1,sizeof(Receipt)};}
static void publish(uint32_t status,unsigned capacity,unsigned end,unsigned added,unsigned reserved,bool created,bool released,bool growth,uint32_t before,uint32_t after){
    // This short receipt-only lock is used only on real reserve/growth/free
    // and failed bounds, never on already committed successful hot paths.
    while(__atomic_exchange_n(&lockword,1,__ATOMIC_ACQUIRE))Sleep(0);
    auto&r=duke_xbox_lazy_scratch_receipt;__atomic_store_n(&r.sequence,++seq,__ATOMIC_SEQ_CST);
    r.status=status;r.capacity=capacity;r.free_before=before;r.free_after=after;
    if(created){++r.creates;++r.owners;r.reserved+=reserved;r.committed+=page;}
    if(growth){++r.growths;r.committed+=added;}
    if(released){++r.releases;--r.owners;r.reserved-=reserved;r.committed-=added;}
    if(growth&&end>r.max_end)r.max_end=end;
    __atomic_store_n(&r.sequence,++seq,__ATOMIC_RELEASE);__atomic_store_n(&lockword,0,__ATOMIC_RELEASE);
}
extern "C" char *port_xbox_lazy_scratch_reserve(unsigned capacity){
    uint32_t before=pages();
    if(!capacity||capacity>UINT32_MAX-2u*page){publish(2,capacity,0,0,0,false,false,false,before,before);return nullptr;}
    unsigned bytes=page+round_page(capacity);char*p=(char*)VirtualAlloc(nullptr,bytes,MEM_RESERVE,PAGE_READWRITE);
    if(!p){publish(3,capacity,0,0,0,false,false,false,before,pages());return nullptr;}
    if(VirtualAlloc(p,page,MEM_COMMIT,PAGE_READWRITE)!=p){VirtualFree(p,0,MEM_RELEASE);publish(4,capacity,0,0,0,false,false,false,before,pages());return nullptr;}
    auto*m=(Owner*)p;*m={tag,capacity,0,bytes,p+page};
    publish(1,capacity,0,0,bytes,true,false,false,before,pages());return m->base;
}
extern "C" int port_xbox_lazy_scratch_prepare(char *base,unsigned used,unsigned count,unsigned stride){
    Owner*m=owner(base);if(!m)return 0;
    // Check the multiplication and the exact original logical capacity before
    // accessing storage or letting the original inline cursor advance.
    if(used>m->capacity||(stride&&count>(m->capacity-used)/stride)){
        auto before=pages();publish(2,m->capacity,used,0,0,false,false,false,before,before);return 0;
    }
    unsigned end=used+count*stride,need=round_page(end);if(need<=m->committed)return 1;
    uint32_t before=pages();unsigned grow=need-m->committed;
    if(VirtualAlloc(base+m->committed,grow,MEM_COMMIT,PAGE_READWRITE)!=base+m->committed){publish(5,m->capacity,end,0,0,false,false,false,before,pages());return 0;}
    m->committed=need;publish(1,m->capacity,end,grow,0,false,false,true,before,pages());return 1;
}
extern "C" int port_xbox_lazy_scratch_release(char *base){
    if(!base)return 1;Owner*m=owner(base);if(!m)return 0;
    unsigned capacity=m->capacity,committed=m->committed+page,reserved=m->reserved;uint32_t before=pages();
    if(!VirtualFree(m,0,MEM_RELEASE)){publish(6,capacity,0,0,0,false,false,false,before,pages());return 0;}
    publish(1,capacity,0,committed,reserved,false,true,false,before,pages());return 1;
}

// Transfer/query use only the trusted source-owned live base, not a stale
// address or arbitrary pointer. Existing prepare/release behavior unchanged.
static Owner *checked_scratch_owner(char *base,unsigned expected){
    Owner*m=owner(base);
    if(!m||!expected||m->capacity!=expected||expected>UINT32_MAX-2u*page)return nullptr;
    unsigned rounded=round_page(expected);
    if(m->committed>rounded||(m->committed&(page-1u))||
       m->reserved!=page+rounded)return nullptr;
    return m;
}
static bool scratch_ranges_disjoint(uintptr_t a,unsigned an,uintptr_t b,unsigned bn){
    if(an>UINTPTR_MAX-a||bn>UINTPTR_MAX-b)return false;
    return a+an<=b||b+bn<=a;
}
extern "C" int port_xbox_lazy_scratch_snapshot(char *base,unsigned expected_capacity,
        port_xbox_lazy_scratch_info_t *out){
    Owner*m=checked_scratch_owner(base,expected_capacity);
    if(!m||!out||!scratch_ranges_disjoint((uintptr_t)m,m->reserved,
            (uintptr_t)out,sizeof(*out)))return 0;
    *out={m->capacity,m->committed,m->reserved};return 1;
}
extern "C" int port_xbox_lazy_scratch_retire_to(char *base,unsigned expected_capacity,
        void *dst,unsigned dst_capacity,unsigned *copied){
    Owner*m=checked_scratch_owner(base,expected_capacity);
    if(!m||!dst||!copied||dst_capacity<expected_capacity)return 0;
    // Never copy metadata, never overlap the old reservation or copied-out
    // word with a caller's new heap owner.
    uintptr_t old=(uintptr_t)m,other=(uintptr_t)dst,out=(uintptr_t)copied;
    if(!scratch_ranges_disjoint(old,m->reserved,other,dst_capacity)||
       !scratch_ranges_disjoint(old,m->reserved,out,sizeof(*copied))||
       !scratch_ranges_disjoint(other,dst_capacity,out,sizeof(*copied)))return 0;
    unsigned n=m->committed<expected_capacity?m->committed:expected_capacity;
    if(n)memcpy(dst,base,n);
    // Even on an actual release failure, destination is unpublished. The
    // caller can free it and stop while the old source pointer is unchanged.
    if(!port_xbox_lazy_scratch_release(base))return 0;
    *copied=n;return 1;
}
