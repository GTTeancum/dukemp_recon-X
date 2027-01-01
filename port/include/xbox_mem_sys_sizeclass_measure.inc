#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_MEM_SYS_SIZECLASS_MEASURE) && DUKEMP_XBOX_MEM_SYS_SIZECLASS_MEASURE
#include <stdint.h>
extern "C" unsigned long GetCurrentThreadId(void);
// Usable-size classes only: the last class is unclassified (>4MiB).
struct mem_sys_sizeclass_bin_t {
    uint32_t blocks,bytes,peak_blocks,peak_bytes,in_events,out_events;
};
struct mem_sys_sizeclass_receipt_t {
    uint32_t magic[4],version,size,sequence,status,invalid,owner_thread,events;
    uint32_t alloc_ok,alloc_fail,realloc_ok,free_ok,live_blocks,live_bytes,peak_blocks,peak_bytes,source_bytes,classes,unclassified;
    mem_sys_sizeclass_bin_t bin[13];
};
typedef char mem_sys_sizeclass_width[(sizeof(mem_sys_sizeclass_receipt_t)==400)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile mem_sys_sizeclass_receipt_t duke_mem_sys_sizeclass_receipt={
    {0x454b5544u,0x4c43534du,0x314c4758u,0x54504352u},1,400,0,0,0,0,0,0,0,0,0,0,0,0,0,0,13,12
};
}
static volatile uint32_t mem_sys_sizeclass_busy;
static uint32_t mem_sys_class(uint32_t usable) {
    static const uint32_t end[12]={32,64,128,256,512,1024,4096,16384,65536,262144,1048576,4194304};
    uint32_t i=0;
    while(i<12&&usable>end[i])++i;
    return i;
}
static void note_mem_sys_sizeclass(uint32_t kind,bool old_live,uint32_t old_size,bool new_live,
                                  uint32_t new_size,uint32_t requested,uint32_t source,uint32_t tid) {
    volatile mem_sys_sizeclass_receipt_t &r=duke_mem_sys_sizeclass_receipt;
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE))return;
    if(__atomic_exchange_n(&mem_sys_sizeclass_busy,1u,__ATOMIC_ACQUIRE)){
        __atomic_fetch_or(&r.invalid,1u,__ATOMIC_RELEASE);return;
    }
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE)){
        __atomic_store_n(&mem_sys_sizeclass_busy,0u,__ATOMIC_RELEASE);return;
    }
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    uint32_t bad=0;
    if(!tid||(r.owner_thread&&r.owner_thread!=tid))bad|=2u;
    if(seq>=0xfffffffcu||r.events>=0x7ffffffeu)bad|=16u;
    if((old_live&&!old_size)||(!old_live&&old_size)||
       (new_live&&(!new_size||new_size<requested))||(!new_live&&new_size))bad|=4u;
    if(kind==1){if(old_live)bad|=4u;}
    else if(kind==2){if(!requested||!new_live)bad|=32u;}
    else if(kind==3){if(!old_live||new_live||requested)bad|=4u;}
    else bad|=4u;
    const uint32_t oi=mem_sys_class(old_size),ni=mem_sys_class(new_size);
    uint64_t next_count=r.live_blocks,next_bytes=r.live_bytes;
    if(old_live){
        if(!r.live_blocks||r.live_bytes<old_size||!r.bin[oi].blocks||r.bin[oi].bytes<old_size)bad|=8u;
        else{--next_count;next_bytes-=old_size;}
    }
    if(new_live){
        uint64_t cb=r.bin[ni].blocks,bb=r.bin[ni].bytes;
        if(old_live&&oi==ni&&cb&&bb>=old_size){--cb;bb-=old_size;}
        if(cb+1>0xffffffffu||bb+new_size>0xffffffffu)bad|=8u;
        ++next_count;next_bytes+=new_size;
    }
    if(next_count>0xffffffffu||next_bytes>0xffffffffu)bad|=8u;
    if(next_bytes!=source)bad|=64u;
    if(bad){
        __atomic_fetch_or(&r.invalid,bad,__ATOMIC_RELEASE);
        __atomic_store_n(&mem_sys_sizeclass_busy,0u,__ATOMIC_RELEASE);return;
    }
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    ++r.events;r.owner_thread=tid;r.status=1;
    if(kind==1){if(new_live)++r.alloc_ok;else ++r.alloc_fail;}
    else if(kind==2)++r.realloc_ok;
    else ++r.free_ok;
    if(old_live){--r.bin[oi].blocks;r.bin[oi].bytes-=old_size;++r.bin[oi].out_events;}
    if(new_live){
        ++r.bin[ni].blocks;r.bin[ni].bytes+=new_size;++r.bin[ni].in_events;
        if(r.bin[ni].blocks>r.bin[ni].peak_blocks)r.bin[ni].peak_blocks=r.bin[ni].blocks;
        if(r.bin[ni].bytes>r.bin[ni].peak_bytes)r.bin[ni].peak_bytes=r.bin[ni].bytes;
    }
    r.live_blocks=(uint32_t)next_count;r.live_bytes=(uint32_t)next_bytes;r.source_bytes=source;
    if(r.live_blocks>r.peak_blocks)r.peak_blocks=r.live_blocks;
    if(r.live_bytes>r.peak_bytes)r.peak_bytes=r.live_bytes;
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
    __atomic_store_n(&mem_sys_sizeclass_busy,0u,__ATOMIC_RELEASE);
}
#endif
