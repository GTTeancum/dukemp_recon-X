// Native lazy virtual commitment for the original fixed light-map scratch.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <string.h>
#include "xbox_lightmap.h"
namespace {
constexpr uint32_t original_bytes=0x40058u;
constexpr uint32_t page_bytes=4096u;
constexpr uint32_t reserve_bytes=(original_bytes+page_bytes-1u)&~(page_bytes-1u);
unsigned char *surface;
uint32_t committed,seq,requests,growths;
uint32_t available(){
    MM_STATISTICS s={};s.Length=sizeof(s);
    return NT_SUCCESS(MmQueryStatistics(&s))?s.AvailablePages:UINT32_MAX;
}
struct LightmapReceipt{
    uint32_t magic[4],version,size,sequence,status,requests,growths,requested,committed,reserved,free_before,free_after;
};
static_assert(sizeof(LightmapReceipt)==60,"light map owner receipt ABI");
}
extern "C" {
alignas(16) volatile LightmapReceipt duke_xbox_lightmap_receipt={
    {0x454b5544,0x50414d4c,0x314c4758,0x54504352},1,sizeof(LightmapReceipt),0,0,0,0,0,0,0,0
};
}
static void publish(uint32_t status,uint32_t bytes,uint32_t before,uint32_t after){
    auto&r=duke_xbox_lightmap_receipt;
    __atomic_store_n(&r.sequence,++seq,__ATOMIC_SEQ_CST);
    r.status=status;r.requests=requests;r.growths=growths;r.requested=bytes;
    r.committed=committed;r.reserved=surface?reserve_bytes:0;
    r.free_before=before;r.free_after=after;
    __atomic_store_n(&r.sequence,++seq,__ATOMIC_RELEASE);
}
extern "C" unsigned char *port_xbox_lightmap_surface(unsigned ow,unsigned oh,unsigned sw,unsigned sh,unsigned mips){
    ++requests;
    const uint32_t before=available();
    const uint64_t orig=(uint64_t)ow*oh,stored=(uint64_t)sw*sh;
    const uint64_t pixels=orig>stored?orig:stored;
    if(pixels>65536u){publish(3,0,before,before);return nullptr;}
    // Non-single-level or degenerate source extents keep the complete
    // original logical surface for any existing padded/mip access.
    uint32_t bytes=(!orig||!stored||mips!=1)?original_bytes:(uint32_t)(pixels*4u+88u);
    if(bytes>original_bytes){publish(3,bytes,before,before);return nullptr;}
    uint32_t need=(bytes+page_bytes-1u)&~(page_bytes-1u);
    if(!surface){
        surface=(unsigned char*)VirtualAlloc(nullptr,reserve_bytes,MEM_RESERVE,PAGE_READWRITE);
        if(!surface){publish(4,bytes,before,available());return nullptr;}
    }
    if(need>committed){
        void*p=VirtualAlloc(surface+committed,need-committed,MEM_COMMIT,PAGE_READWRITE);
        if(p!=surface+committed){publish(5,bytes,before,available());return nullptr;}
        committed=need;++growths;
    }
    publish(1,bytes,before,available());return surface;
}
#ifdef DUKEMP_XBOX_LIGHTMAP_FIXTURE
extern "C" int port_xbox_lightmap_fixture_release(){
    if(!surface)return 1;
    if(!VirtualFree(surface,0,MEM_RELEASE))return 0;
    surface=nullptr;committed=0;return 1;
}
#endif
