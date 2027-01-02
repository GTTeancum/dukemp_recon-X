// Optional aggregate original id_sys capacity owner receipt. No IDs or node contents.
// Only successful original grow and ordinary constructor/destructor completion.
#include <stdint.h>
#include <stddef.h>
extern "C" unsigned long GetCurrentThreadId(void);
extern size_t port_block_size(void*);
struct idcap_bin_t {uint32_t arrays,requested,usable;};
struct idcap_receipt_t {
    uint32_t magic[4],version,size,sequence,status,invalid,owner_thread,events;
    uint32_t ctors,dtors,live_objects,grow_first,grow_resize,drop_array,live_arrays;
    uint32_t live_req,live_usable,peak_req,peak_usable,max_req,max_usable;
    uint32_t added_req_lo,added_req_hi,retired_req_lo,retired_req_hi;
    uint32_t added_use_lo,added_use_hi,retired_use_lo,retired_use_hi;
    idcap_bin_t bin[6];
};
typedef char idcap_abi[(sizeof(idcap_receipt_t)==200)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile idcap_receipt_t duke_xbox_id_capacity_receipt={
    {0x454b5544u,0x50434449u,0x314c4758u,0x54504352u},1,200
};
}
static uint32_t idcap_busy;
static void idcap_bad(uint32_t why){
    __atomic_fetch_or(&duke_xbox_id_capacity_receipt.invalid,why,__ATOMIC_RELEASE);
}
static uint64_t idcap_u64(uint32_t l,uint32_t h){return (uint64_t)l+((uint64_t)h<<32);}
static void idcap_put(volatile uint32_t &l,volatile uint32_t &h,uint64_t n){
    l=(uint32_t)n;h=(uint32_t)(n>>32);
}
static unsigned idcap_class(uint32_t n){
    const uint32_t ends[5]={16384,65536,262144,1048576,4194304};
    unsigned i=0;while(i<5&&n>ends[i])++i;return i;
}
static bool idcap_extent(int count,bool owns,size_t usable,unsigned width,uint32_t &req){
    if(width!=20||count<0||((uint32_t)count&255u)||(!count)!=(!owns))return false;
    const uint64_t bytes=(uint64_t)(uint32_t)count*width;
    if(bytes>0xffffffffu||usable>0xffffffffu||
       (owns&&usable<bytes)||(!owns&&usable))return false;
    req=(uint32_t)bytes;return true;
}
static bool idcap_valid(const volatile idcap_receipt_t &r){
    uint64_t n=0,q=0,u=0;
    for(unsigned i=0;i<6;++i){n+=r.bin[i].arrays;q+=r.bin[i].requested;u+=r.bin[i].usable;}
    const uint64_t ar=idcap_u64(r.added_req_lo,r.added_req_hi),rr=idcap_u64(r.retired_req_lo,r.retired_req_hi);
    const uint64_t au=idcap_u64(r.added_use_lo,r.added_use_hi),ru=idcap_u64(r.retired_use_lo,r.retired_use_hi);
    return (uint64_t)r.ctors+r.dtors+r.grow_first+r.grow_resize==r.events&&
        r.ctors>=r.dtors&&r.ctors-r.dtors==r.live_objects&&
        r.grow_first>=r.drop_array&&r.grow_first-r.drop_array==r.live_arrays&&
        r.live_arrays<=r.live_objects&&n==r.live_arrays&&q==r.live_req&&u==r.live_usable&&
        ar>=rr&&ar-rr==r.live_req&&au>=ru&&au-ru==r.live_usable&&
        r.live_req<=r.live_usable&&r.live_req<=r.peak_req&&r.live_usable<=r.peak_usable&&
        r.max_req<=r.peak_req&&r.max_usable<=r.peak_usable;
}
static void idcap_note(unsigned kind,int old_count,bool old_live,size_t old_size,
                       int new_count,bool new_live,size_t new_size,unsigned width){
    volatile idcap_receipt_t &r=duke_xbox_id_capacity_receipt;
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE))return;
    if(__atomic_exchange_n(&idcap_busy,1u,__ATOMIC_ACQUIRE)){idcap_bad(1);return;}
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE)){
        __atomic_store_n(&idcap_busy,0u,__ATOMIC_RELEASE);return;
    }
    const uint32_t tid=(uint32_t)GetCurrentThreadId();
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    uint32_t old_req=0,new_req=0,bad=0;
    if(!tid||(r.owner_thread&&r.owner_thread!=tid))bad|=2;
    if(seq>=0xfffffffcu||r.events>=0x7ffffffeu||seq!=2u*r.events||!idcap_valid(r))bad|=4;
    if(!idcap_extent(old_count,old_live,old_size,width,old_req)||
       !idcap_extent(new_count,new_live,new_size,width,new_req))bad|=8;
    if(kind==1){if(old_live||new_live)bad|=8;}
    else if(kind==2){if(!r.live_objects||!new_live||new_count<=old_count)bad|=8;}
    else if(kind==3){if(!r.live_objects||new_live)bad|=8;}
    else bad|=8;
    if(bad){idcap_bad(bad);__atomic_store_n(&idcap_busy,0u,__ATOMIC_RELEASE);return;}
    const unsigned oi=idcap_class((uint32_t)old_size),ni=idcap_class((uint32_t)new_size);
    if(old_live&&(!r.live_arrays||r.live_req<old_req||r.live_usable<old_size||
       !r.bin[oi].arrays||r.bin[oi].requested<old_req||r.bin[oi].usable<old_size))bad|=16;
    const uint64_t nr=(uint64_t)r.live_req+new_req,nu=(uint64_t)r.live_usable+new_size;
    const uint64_t ar=idcap_u64(r.added_req_lo,r.added_req_hi),rr=idcap_u64(r.retired_req_lo,r.retired_req_hi);
    const uint64_t au=idcap_u64(r.added_use_lo,r.added_use_hi),ru=idcap_u64(r.retired_use_lo,r.retired_use_hi);
    if(nr<old_req||nu<old_size||nr-old_req>0xffffffffu||nu-old_size>0xffffffffu||
       ar>~(uint64_t)0-new_req||rr>~(uint64_t)0-old_req||
       au>~(uint64_t)0-new_size||ru>~(uint64_t)0-old_size)bad|=16;
    if(kind==2&&!old_live&&r.live_arrays>=r.live_objects)bad|=16;
    if(kind==3&&!old_live&&r.live_arrays>=r.live_objects)bad|=16;
    if(bad){idcap_bad(bad);__atomic_store_n(&idcap_busy,0u,__ATOMIC_RELEASE);return;}
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    r.owner_thread=tid;r.status=1;++r.events;
    if(kind==1){++r.ctors;++r.live_objects;}
    else if(kind==2){if(old_live)++r.grow_resize;else ++r.grow_first;}
    else {++r.dtors;--r.live_objects;if(old_live)++r.drop_array;}
    if(old_live){--r.live_arrays;--r.bin[oi].arrays;r.bin[oi].requested-=old_req;r.bin[oi].usable-=(uint32_t)old_size;}
    if(new_live){++r.live_arrays;++r.bin[ni].arrays;r.bin[ni].requested+=new_req;r.bin[ni].usable+=(uint32_t)new_size;}
    r.live_req=(uint32_t)(nr-old_req);r.live_usable=(uint32_t)(nu-old_size);
    if(r.peak_req<r.live_req)r.peak_req=r.live_req;
    if(r.peak_usable<r.live_usable)r.peak_usable=r.live_usable;
    if(r.max_req<new_req)r.max_req=new_req;
    if(r.max_usable<new_size)r.max_usable=(uint32_t)new_size;
    idcap_put(r.added_req_lo,r.added_req_hi,ar+new_req);
    idcap_put(r.retired_req_lo,r.retired_req_hi,rr+old_req);
    idcap_put(r.added_use_lo,r.added_use_hi,au+new_size);
    idcap_put(r.retired_use_lo,r.retired_use_hi,ru+old_size);
    if(!idcap_valid(r)){idcap_bad(32);r.status=2;}
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
    __atomic_store_n(&idcap_busy,0u,__ATOMIC_RELEASE);
}
