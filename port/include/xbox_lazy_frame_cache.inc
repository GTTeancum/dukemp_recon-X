// Separate typed owner receipt. The old CRT-usable observer is incompatible
// with VM storage; never query mem_sys_size on a reserved scratch base.
#if defined(DUKEMP_XBOX_REND_CACHE_MEASURE)
#error "frame cache measurement and lazy owner are mutually exclusive"
#endif
#include "xbox_lazy_scratch.h"
#include <stdint.h>
extern unsigned int mem_sys_size(void *);
static unsigned cache_lazy_backing; // nonzero iff this source owns a lazy range
static uint32_t frame_cache_sequence,frame_cache_logical,frame_cache_backing,
    frame_cache_peak,frame_cache_copied,frame_cache_creates,frame_cache_closes,
    frame_cache_promotions,frame_cache_growths;
struct port_xbox_lazy_frame_receipt_t {
    uint32_t magic[4],version,size,sequence,status,owner_kind,
      creates,closes,promotions,growths,logical,backing,data_committed,reserved,
      heap_usable,peak_rounded,copied;
};
typedef char port_xbox_lazy_frame_receipt_check[sizeof(port_xbox_lazy_frame_receipt_t)==80?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile port_xbox_lazy_frame_receipt_t
duke_xbox_lazy_frame_cache_receipt={
    {0x454b5544u,0x5a4c4346u,0x314c4758u,0x54504352u},
    1u,sizeof(port_xbox_lazy_frame_receipt_t),0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
// kind: 0 none/closed, 1 actual shared VM scratch, 2 ordinary heap.
// status: 1 live, 2 closed, 3 reserve fail, 4 commit fail,
// 5 new heap allocation fail, 6 transfer/release fail, 7 invalid receipt.
static void cache_lazy_publish(uint32_t status,uint32_t kind){
    port_xbox_lazy_scratch_info_t info={0,0,0};uint32_t heap=0;
    if(kind==1){
        if(!cache_lazy_backing||cache_lazy_backing!=frame_cache_backing||
           !port_xbox_lazy_scratch_snapshot(cache_buffer,cache_lazy_backing,&info))status=7;
    }else if(kind==2){
        if(cache_lazy_backing||!cache_buffer||(heap=mem_sys_size(cache_buffer))<frame_cache_backing)status=7;
    }
    volatile port_xbox_lazy_frame_receipt_t &r=duke_xbox_lazy_frame_cache_receipt;
    __atomic_store_n(&r.sequence,++frame_cache_sequence,__ATOMIC_SEQ_CST);
    r.status=status;r.owner_kind=kind;r.creates=frame_cache_creates;r.closes=frame_cache_closes;
    r.promotions=frame_cache_promotions;r.growths=frame_cache_growths;
    r.logical=frame_cache_logical;r.backing=frame_cache_backing;
    r.data_committed=info.data_committed;r.reserved=info.reserved;r.heap_usable=heap;
    r.peak_rounded=frame_cache_peak;r.copied=frame_cache_copied;
    __atomic_store_n(&r.sequence,++frame_cache_sequence,__ATOMIC_RELEASE);
}
static void cache_lazy_peak(unsigned end){
    if(end<=frame_cache_peak)return;
    frame_cache_peak=end;cache_lazy_publish(1,cache_lazy_backing?1u:2u);
}
