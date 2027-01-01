// Optional original PML list observation; only completed lookup/lifecycle counts.
// No resource names, pointers, contents, extra searches, or ownership changes.
#include <stdint.h>
extern "C" unsigned long GetCurrentThreadId(void);
struct pml_lookup_receipt_t {
    uint32_t magic[4],version,size,sequence,status,invalid,owner_thread,period,
        lookups,hits,misses,visits,name_tests,zero_hash,hit_visits,miss_visits,
        hit_names,miss_names,last_probe,last_hit,last_gross_saved,last_extra,max_scan,
        init_count,shutdown_count,evictions,insertions,shutdown_removed,live,
        null_hits,null_misses,max_live,hit_band[6],hit_band_visits[6];
};
static_assert(sizeof(pml_lookup_receipt_t)==188,"PML lookup receipt ABI");
extern "C" {__attribute__((aligned(16))) volatile pml_lookup_receipt_t duke_xbox_pml_lookup_receipt={
    {0x454b5544,0x4c4d5050,0x314c4758,0x54504352},1,sizeof(pml_lookup_receipt_t)
};}
struct pml_lookup_call {bool active,zero_hash,evicted;uint32_t visits,names;};
static pml_lookup_receipt_t pll;
static uint32_t pll_seq,pll_thread,pll_previous;
static bool pll_live,pll_busy,pll_closing;
enum {pll_period=128,pll_limit=64};
static void pll_bad(uint32_t why){__atomic_fetch_or(&duke_xbox_pml_lookup_receipt.invalid,why,__ATOMIC_RELEASE);}
static bool pll_ok(){return !__atomic_load_n(&duke_xbox_pml_lookup_receipt.invalid,__ATOMIC_ACQUIRE);}
static void pll_add(uint32_t &v,uint32_t n){if(n>~0u-v)pll_bad(1);else v+=n;}
static void pll_max(uint32_t &v,uint32_t n){if(n>v)v=n;}
static bool pll_owner(){
    if(!pll_ok())return false;
    const uint32_t tid=(uint32_t)GetCurrentThreadId();
    uint32_t old=__atomic_load_n(&pll_thread,__ATOMIC_ACQUIRE);
    if(!tid){pll_bad(2);return false;}
    if(!old){
        __atomic_compare_exchange_n(&pll_thread,&old,tid,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
        old=__atomic_load_n(&pll_thread,__ATOMIC_ACQUIRE);
    }
    if(old!=tid){pll_bad(2);return false;}
    return pll_ok();
}
static unsigned pll_band(uint32_t n){return n<=1?0u:n<=4?1u:n<=8?2u:n<=16?3u:n<=32?4u:5u;}
static void pll_publish(){
    uint64_t bands=0,visits=0;
    for(unsigned i=0;i<6;++i){bands+=pll.hit_band[i];visits+=pll.hit_band_visits[i];}
    if((uint64_t)pll.hits+pll.misses!=pll.lookups||(uint64_t)pll.hit_visits+pll.miss_visits!=pll.visits||
       (uint64_t)pll.hit_names+pll.miss_names!=pll.name_tests||pll.name_tests>pll.visits||
       pll.hit_names<pll.hits||bands!=pll.hits||visits!=pll.hit_visits||
       (uint64_t)pll.last_hit+pll.last_extra!=pll.last_probe||pll.last_probe>pll.lookups||
       pll.last_hit>pll.hits||pll.last_gross_saved>pll.hit_visits||
       pll.insertions!=pll.misses||(uint64_t)pll.evictions+pll.shutdown_removed+pll.live!=pll.insertions||
       pll.live>pll_limit||pll.max_live>pll_limit||pll.max_scan>pll_limit||
       pll.null_hits>pll.hits||pll.null_misses>pll.misses||pll.zero_hash>pll.lookups||
       pll.shutdown_count>pll.init_count||pll.init_count-pll.shutdown_count!=(unsigned)pll_live)pll_bad(4);
    pll.owner_thread=pll_thread;pll.period=pll_period;
    if(pll_seq>=0xfffffffdu){pll_bad(1);return;}
    __atomic_store_n(&duke_xbox_pml_lookup_receipt.sequence,++pll_seq,__ATOMIC_SEQ_CST);
    duke_xbox_pml_lookup_receipt.status=pll_ok()?1u:2u;
    const unsigned char *s=(const unsigned char*)&pll+9u*sizeof(uint32_t);
    volatile unsigned char *d=(volatile unsigned char*)&duke_xbox_pml_lookup_receipt+9u*sizeof(uint32_t);
    for(unsigned i=0;i<sizeof(pll)-9u*sizeof(uint32_t);++i)d[i]=s[i];
    __atomic_store_n(&duke_xbox_pml_lookup_receipt.sequence,++pll_seq,__ATOMIC_RELEASE);
}
static void pll_init(){
    if(!pll_owner())return;
    if(pll_live||pll_busy||pll_closing||pll.live){pll_bad(4);return;}
    pll_previous=0;pll_live=true;pll_add(pll.init_count,1);pll_publish();
}
static void pll_close_begin(){
    if(!pll_owner())return;
    if(!pll_live||pll_busy||pll_closing){pll_bad(4);return;}
    pll_previous=0;pll_closing=true;
}
static void pll_close_removed(){
    if(!pll_ok())return;
    if(!pll_closing||!pll.live){pll_bad(4);return;}
    --pll.live;pll_add(pll.shutdown_removed,1);
}
static void pll_close_end(){
    if(!pll_ok())return;
    if(!pll_closing||pll.live||pll_busy){pll_bad(4);return;}
    pll_live=pll_closing=false;pll_add(pll.shutdown_count,1);pll_publish();
}
static pml_lookup_call pll_begin(bool zero){
    pml_lookup_call q={};if(!pll_owner())return q;
    if(!pll_live||pll_closing||pll_busy){pll_bad(4);return q;}
    pll_busy=true;q.active=true;q.zero_hash=zero;return q;
}
static void pll_done(pml_lookup_call q,bool hit,bool empty){
    if(!q.active||!pll_ok())return;
    if(!pll_busy||q.visits>pll_limit||q.names>q.visits||
       (hit&&(!q.visits||!q.names||q.visits>pll.live||q.evicted))||
       (!hit&&(q.visits!=pll.live||q.evicted!=(pll.live==pll_limit)))){pll_bad(4);return;}
    pll_add(pll.lookups,1);pll_add(pll.visits,q.visits);pll_add(pll.name_tests,q.names);
    if(q.zero_hash)pll_add(pll.zero_hash,1);
    pll_max(pll.max_scan,q.visits);
    // Stable list between completed hits; ordinal is enough, no reference retained.
    if(pll_previous){
        pll_add(pll.last_probe,1);
        if(hit&&q.visits==pll_previous){
            pll_add(pll.last_hit,1);pll_add(pll.last_gross_saved,q.visits-1);
        }else pll_add(pll.last_extra,1);
    }
    if(hit){
        pll_add(pll.hits,1);pll_add(pll.hit_visits,q.visits);pll_add(pll.hit_names,q.names);
        if(empty)pll_add(pll.null_hits,1);
        const unsigned band=pll_band(q.visits);pll_add(pll.hit_band[band],1);pll_add(pll.hit_band_visits[band],q.visits);
        pll_previous=q.visits;
    }else{
        pll_previous=0;pll_add(pll.misses,1);pll_add(pll.miss_visits,q.visits);pll_add(pll.miss_names,q.names);
        if(empty)pll_add(pll.null_misses,1);
        if(q.evicted){--pll.live;pll_add(pll.evictions,1);}
        pll_add(pll.live,1);pll_add(pll.insertions,1);pll_max(pll.max_live,pll.live);
    }
    pll_busy=false;
    if(pll.lookups==1||!(pll.lookups&(pll_period-1u))||!pll_ok())pll_publish();
}
