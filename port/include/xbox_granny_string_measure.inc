#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_STRING_MEASURE) && DUKEMP_XBOX_GRANNY_STRING_MEASURE
#include <stdint.h>
#include "port.h"
extern "C" unsigned long GetCurrentThreadId(void);
struct granny_string_receipt_t {
    uint32_t magic[4],version,size,sequence,status,invalid,owner_thread,events,created,released,live,peak_live;
    uint32_t header_bytes,text_bytes,requested,peak_usable,peak_requested,max_text,alloc_usable_lo,alloc_usable_hi,free_usable_lo,free_usable_hi;
};
typedef char granny_string_width[(sizeof(granny_string_receipt_t)==100&&sizeof(string_block)==12)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile granny_string_receipt_t duke_granny_string_receipt={
    {0x454b5544u,0x52545347u,0x314c4758u,0x54504352u},1,100
};
}
static volatile uint32_t granny_string_busy;
static void note_granny_string(bool create,uint32_t length,uint32_t header,uint32_t text,uint32_t tid) {
    volatile granny_string_receipt_t &r=duke_granny_string_receipt;
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE))return;
    if(__atomic_exchange_n(&granny_string_busy,1u,__ATOMIC_ACQUIRE)){
        __atomic_fetch_or(&r.invalid,1u,__ATOMIC_RELEASE);return;
    }
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE)){
        __atomic_store_n(&granny_string_busy,0u,__ATOMIC_RELEASE);return;
    }
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    const uint64_t req=(uint64_t)length+13u,bytes=(uint64_t)header+text,max64=~(uint64_t)0;
    uint64_t alloc=((uint64_t)r.alloc_usable_hi<<32)|r.alloc_usable_lo;
    uint64_t freed=((uint64_t)r.free_usable_hi<<32)|r.free_usable_lo;
    uint32_t bad=0;
    if(!tid||(r.owner_thread&&r.owner_thread!=tid))bad|=2u;
    if(seq>=0xfffffffcu||r.events>=0x7ffffffeu)bad|=16u;
    if(header<12u||(uint64_t)text<(uint64_t)length+1u||req>0xffffffffu||bytes>0xffffffffu)bad|=4u;
    if(create){
        if((uint64_t)r.header_bytes+header>0xffffffffu||(uint64_t)r.text_bytes+text>0xffffffffu||
           (uint64_t)r.header_bytes+r.text_bytes+bytes>0xffffffffu||(uint64_t)r.requested+req>0xffffffffu||
           alloc>max64-bytes||r.live==0xffffffffu)bad|=8u;
    }else if(!r.live||r.header_bytes<header||r.text_bytes<text||r.requested<req||freed>max64-bytes)bad|=8u;
    if(bad){__atomic_fetch_or(&r.invalid,bad,__ATOMIC_RELEASE);__atomic_store_n(&granny_string_busy,0u,__ATOMIC_RELEASE);return;}
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    ++r.events;r.owner_thread=tid;r.status=1;
    if(create){
        ++r.created;++r.live;r.header_bytes+=header;r.text_bytes+=text;r.requested+=(uint32_t)req;alloc+=bytes;
        if(r.live>r.peak_live)r.peak_live=r.live;
        if(r.header_bytes+r.text_bytes>r.peak_usable)r.peak_usable=r.header_bytes+r.text_bytes;
        if(r.requested>r.peak_requested)r.peak_requested=r.requested;
        if(length>r.max_text)r.max_text=length;
    }else{
        ++r.released;--r.live;r.header_bytes-=header;r.text_bytes-=text;r.requested-=(uint32_t)req;freed+=bytes;
    }
    r.alloc_usable_lo=(uint32_t)alloc;r.alloc_usable_hi=(uint32_t)(alloc>>32);
    r.free_usable_lo=(uint32_t)freed;r.free_usable_hi=(uint32_t)(freed>>32);
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
    __atomic_store_n(&granny_string_busy,0u,__ATOMIC_RELEASE);
}
static void note_granny_string_created(string_block *b) {
    const uint32_t h=(uint32_t)port_block_size(b),t=(uint32_t)port_block_size(b->Text);
    note_granny_string(true,b->Length,h,t,(uint32_t)GetCurrentThreadId());
}
#endif
