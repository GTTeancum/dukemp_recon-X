// Named numeric receipt only; no source contents, allocation or state writes.
#include "xbox_rend_cache_measure.h"
extern unsigned int mem_sys_size(void *);
enum port_rend_cache_sample_kind { RCM_INIT,RCM_ACCEPT,RCM_REJECT,RCM_RESET,RCM_GROW,RCM_CLOSE };
struct port_rend_cache_receipt_t {
    uint32_t magic[4],version,size,sequence,invalid;
    port_rend_cache_measure_t state;
};
typedef char port_rend_cache_receipt_check[sizeof(port_rend_cache_receipt_t)==104?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile port_rend_cache_receipt_t
duke_xbox_rend_cache_capacity_receipt={
    {0x454b5544u,0x50414352u,0x31534656u,0x54504352u},
    1u,sizeof(port_rend_cache_receipt_t),0,0,{0}
};
}
static port_rend_cache_measure_t port_rend_cache_samples;
static uint32_t port_rend_cache_sample_busy;
static uint32_t port_rend_cache_cursor() {
    uintptr_t base=(uintptr_t)cache_buffer,next=(uintptr_t)cache_next;
    return base&&next>=base&&next-base<=0xffffffffu?(uint32_t)(next-base):0xffffffffu;
}
static void port_rend_cache_observe(port_rend_cache_sample_kind kind,
        uint32_t a=0,uint32_t b=0,uint32_t c=0,uint32_t d=0) {
    volatile port_rend_cache_receipt_t &r=duke_xbox_rend_cache_capacity_receipt;
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE))return;
    uint32_t expected=0;
    if(!__atomic_compare_exchange_n(&port_rend_cache_sample_busy,&expected,1u,false,
            __ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
        __atomic_store_n(&r.invalid,1u,__ATOMIC_RELEASE);return;
    }
    if(!__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE)){
        uint32_t old_peak=port_rend_cache_samples.peak_rounded;
        bool ok=false;
        switch(kind){
        case RCM_INIT:ok=port_rend_cache_init_sample(port_rend_cache_samples,a,b);break;
        case RCM_ACCEPT:case RCM_REJECT:
            ok=port_rend_cache_range_sample(port_rend_cache_samples,a,b,c,d,kind==RCM_ACCEPT);break;
        case RCM_RESET:ok=port_rend_cache_reset_sample(port_rend_cache_samples,a,b,c!=0);break;
        case RCM_GROW:ok=port_rend_cache_growth_sample(port_rend_cache_samples,a,b);break;
        case RCM_CLOSE:ok=port_rend_cache_close_sample(port_rend_cache_samples);break;
        }
        if(!ok)__atomic_store_n(&r.invalid,1u,__ATOMIC_RELEASE);
        // Record every accepted transition privately. Publish a new peak
        // immediately; otherwise publish on reset/reject/init/grow/close.
        // Thus peak is current while counters may be sampled.
        else if(kind!=RCM_ACCEPT || port_rend_cache_samples.peak_rounded!=old_peak){
            uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
            if(seq>0xfffffffdu)__atomic_store_n(&r.invalid,1u,__ATOMIC_RELEASE);
            else {
                __atomic_store_n(&r.sequence,seq+1u,__ATOMIC_SEQ_CST);
                const unsigned char *src=(const unsigned char*)&port_rend_cache_samples;
                volatile unsigned char *dst=(volatile unsigned char*)&r.state;
                for(unsigned i=0;i<sizeof(port_rend_cache_measure_t);++i)dst[i]=src[i];
                __atomic_store_n(&r.sequence,seq+2u,__ATOMIC_RELEASE);
            }
        }
    }
    __atomic_store_n(&port_rend_cache_sample_busy,0u,__ATOMIC_RELEASE);
}
