// Passive exact completed level-view owner accounting, no geometry/visibility data.
#include <stdint.h>
#include <stddef.h>
extern "C" unsigned long GetCurrentThreadId(void);
extern size_t port_block_size(void*);
enum {LVC_VIEWS,LVC_ARRAYS,LVC_SECTORS,LVC_USED,LVC_ROOM,LVC_META_REQ,LVC_META_USE,LVC_SPHERE_REQ,LVC_SPHERE_USE,LVC_N};
struct lvc_receipt_t {
    uint32_t magic[4],version,size,sequence,status,invalid,owner_thread,events,created,dropped;
    uint32_t live[LVC_N],peak[LVC_N],peak_total_req,peak_total_use,peak_slack;
    uint32_t added_req_lo,added_req_hi,dropped_req_lo,dropped_req_hi;
    uint32_t added_use_lo,added_use_hi,dropped_use_lo,dropped_use_hi;
};
typedef char lvc_abi[(sizeof(lvc_receipt_t)==168)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile lvc_receipt_t duke_xbox_level_view_capacity_receipt={
    {0x454b5544u,0x5043564cu,0x314c4758u,0x54504352u},1,168
};
}
// Private bounded observer identities, never exported. No source list scan.
struct lvc_slot_t {void *view,*spheres;uint32_t q[LVC_N];};
enum {LVC_SLOTS=64};
static lvc_slot_t lvc_slots[LVC_SLOTS];
static uint32_t lvc_busy,lvc_pending;
static void lvc_bad(uint32_t bit){
    __atomic_fetch_or(&duke_xbox_level_view_capacity_receipt.invalid,bit,__ATOMIC_RELEASE);
}
static uint64_t lvc_get64(uint32_t l,uint32_t h){return (uint64_t)l+((uint64_t)h<<32);}
static void lvc_put64(volatile uint32_t &l,volatile uint32_t &h,uint64_t n){l=(uint32_t)n;h=(uint32_t)(n>>32);}
static void lvc_unlock(){__atomic_store_n(&lvc_busy,0u,__ATOMIC_RELEASE);}
static bool lvc_valid(const volatile lvc_receipt_t&r){
    const volatile uint32_t*q=r.live;
    const uint64_t req=(uint64_t)q[LVC_META_REQ]+q[LVC_SPHERE_REQ],use=(uint64_t)q[LVC_META_USE]+q[LVC_SPHERE_USE];
    const uint64_t ar=lvc_get64(r.added_req_lo,r.added_req_hi),dr=lvc_get64(r.dropped_req_lo,r.dropped_req_hi);
    const uint64_t au=lvc_get64(r.added_use_lo,r.added_use_hi),du=lvc_get64(r.dropped_use_lo,r.dropped_use_hi);
    if((uint64_t)r.created+r.dropped!=r.events||r.created<r.dropped||r.created-r.dropped!=q[LVC_VIEWS]||
       q[LVC_VIEWS]>LVC_SLOTS||q[LVC_ARRAYS]>q[LVC_VIEWS]||q[LVC_USED]>q[LVC_ROOM]||
       (uint64_t)q[LVC_ROOM]*80u!=q[LVC_SPHERE_REQ]||
       (uint64_t)q[LVC_VIEWS]*36u+(uint64_t)q[LVC_SECTORS]*24u!=q[LVC_META_REQ]||
       q[LVC_META_REQ]>q[LVC_META_USE]||q[LVC_SPHERE_REQ]>q[LVC_SPHERE_USE]||
       ar<dr||ar-dr!=req||au<du||au-du!=use||req>r.peak_total_req||use>r.peak_total_use||
       (uint64_t)(q[LVC_ROOM]-q[LVC_USED])*80u>r.peak_slack)return false;
    for(unsigned i=0;i<LVC_N;++i)if(q[i]>r.peak[i])return false;
    return true;
}
static bool lvc_enter(bool finishing){
    volatile lvc_receipt_t&r=duke_xbox_level_view_capacity_receipt;
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE))return false;
    if(__atomic_exchange_n(&lvc_busy,1u,__ATOMIC_ACQUIRE)){lvc_bad(1);return false;}
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE)){lvc_unlock();return false;}
    const uint32_t tid=(uint32_t)GetCurrentThreadId(),seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    uint32_t bad=0;
    if(!tid||(r.owner_thread&&r.owner_thread!=tid))bad|=2;
    if(finishing!=!!lvc_pending||seq>=0xfffffffcu||seq!=2u*r.events||!lvc_valid(r))bad|=4;
    if(bad){lvc_bad(bad);lvc_unlock();return false;}
    return true;
}
static bool lvc_apply(const lvc_slot_t&s,bool create){
    volatile lvc_receipt_t&r=duke_xbox_level_view_capacity_receipt;
    uint32_t q[LVC_N];
    for(unsigned i=0;i<LVC_N;++i){
        if(create){if(s.q[i]>0xffffffffu-r.live[i])return false;q[i]=r.live[i]+s.q[i];}
        else {if(s.q[i]>r.live[i])return false;q[i]=r.live[i]-s.q[i];}
    }
    const uint64_t req=(uint64_t)s.q[LVC_META_REQ]+s.q[LVC_SPHERE_REQ],use=(uint64_t)s.q[LVC_META_USE]+s.q[LVC_SPHERE_USE];
    const uint64_t live_req=(uint64_t)q[LVC_META_REQ]+q[LVC_SPHERE_REQ],live_use=(uint64_t)q[LVC_META_USE]+q[LVC_SPHERE_USE];
    uint64_t ar=lvc_get64(r.added_req_lo,r.added_req_hi),dr=lvc_get64(r.dropped_req_lo,r.dropped_req_hi);
    uint64_t au=lvc_get64(r.added_use_lo,r.added_use_hi),du=lvc_get64(r.dropped_use_lo,r.dropped_use_hi);
    if(live_req>0xffffffffu||live_use>0xffffffffu||q[LVC_USED]>q[LVC_ROOM]||q[LVC_VIEWS]>LVC_SLOTS)return false;
    if(create){if(ar>~(uint64_t)0-req||au>~(uint64_t)0-use)return false;ar+=req;au+=use;}
    else {if(dr>~(uint64_t)0-req||du>~(uint64_t)0-use)return false;dr+=req;du+=use;}
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    __atomic_store_n(&r.sequence,seq+1u,__ATOMIC_SEQ_CST);
    if(!r.owner_thread)r.owner_thread=(uint32_t)GetCurrentThreadId();
    r.status=1;++r.events;if(create)++r.created;else ++r.dropped;
    for(unsigned i=0;i<LVC_N;++i){r.live[i]=q[i];if(r.peak[i]<q[i])r.peak[i]=q[i];}
    if(r.peak_total_req<live_req)r.peak_total_req=(uint32_t)live_req;
    if(r.peak_total_use<live_use)r.peak_total_use=(uint32_t)live_use;
    const uint32_t slack=(q[LVC_ROOM]-q[LVC_USED])*80u;
    if(r.peak_slack<slack)r.peak_slack=slack;
    lvc_put64(r.added_req_lo,r.added_req_hi,ar);lvc_put64(r.dropped_req_lo,r.dropped_req_hi,dr);
    lvc_put64(r.added_use_lo,r.added_use_hi,au);lvc_put64(r.dropped_use_lo,r.dropped_use_hi,du);
    const bool ok=lvc_valid(r);
    if(!ok){r.status=2;lvc_bad(16);}
    __atomic_store_n(&r.sequence,seq+2u,__ATOMIC_RELEASE);return ok;
}
static void lvc_new(void*view,void*spheres,uint32_t sectors,int used,int room){
    if(!lvc_enter(false))return;
    const uint64_t mr=36u+(uint64_t)sectors*24u,sr=(uint64_t)(uint32_t)room*80u;
    if(!view||((uintptr_t)view&15u)||used<0||room<used||(room&1)||
       (uint64_t)(uint32_t)room>2u*(uint64_t)(uint32_t)used||
       (!!spheres!=!!room)||(spheres&&(((uintptr_t)spheres&15u)||spheres==view))||
       mr>0xffffffffu||sr>0xffffffffu){lvc_bad(8);lvc_unlock();return;}
    unsigned slot=LVC_SLOTS;
    for(unsigned i=0;i<LVC_SLOTS;++i){
        const lvc_slot_t&s=lvc_slots[i];
        if(!s.view){if(slot==LVC_SLOTS)slot=i;continue;}
        if(s.view==view||s.spheres==view||(spheres&&(s.view==spheres||s.spheres==spheres))){
            lvc_bad(8);lvc_unlock();return;
        }
    }
    if(slot==LVC_SLOTS){lvc_bad(8);lvc_unlock();return;}
    const size_t mu=port_block_size(view),su=spheres?port_block_size(spheres):0;
    if(mu<mr||mu>0xffffffffu||su<sr||su>0xffffffffu){lvc_bad(8);lvc_unlock();return;}
    lvc_slot_t s={view,spheres,{1u,(uint32_t)!!spheres,sectors,(uint32_t)used,(uint32_t)room,(uint32_t)mr,(uint32_t)mu,(uint32_t)sr,(uint32_t)su}};
    if(lvc_apply(s,true))lvc_slots[slot]=s;else lvc_bad(16);
    lvc_unlock();
}
static uint32_t lvc_before_drop(void*view,void*spheres){
    if(!lvc_enter(false))return 0;
    for(unsigned i=0;i<LVC_SLOTS;++i){
        const lvc_slot_t&s=lvc_slots[i];
        if(s.view==view&&view){
            if(s.spheres!=spheres||port_block_size(view)!=s.q[LVC_META_USE]||
               (spheres?port_block_size(spheres):0)!=s.q[LVC_SPHERE_USE])break;
            lvc_pending=i+1u;lvc_unlock();return i+1u;
        }
    }
    lvc_bad(8);lvc_unlock();return 0;
}
static void lvc_drop_done(uint32_t token){
    if(!token||!lvc_enter(true))return;
    if(token!=lvc_pending||token>LVC_SLOTS||!lvc_slots[token-1].view){
        lvc_bad(8);lvc_unlock();return;
    }
    if(lvc_apply(lvc_slots[token-1],false)){
        lvc_slot_t empty={};lvc_slots[token-1]=empty;lvc_pending=0;
    }else lvc_bad(16);
    lvc_unlock();
}
