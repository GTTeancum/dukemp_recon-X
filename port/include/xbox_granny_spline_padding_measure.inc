#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_SPLINE_PADDING_MEASURE) && DUKEMP_XBOX_GRANNY_SPLINE_PADDING_MEASURE
#include <stdint.h>
#include "port.h"
extern "C" unsigned long GetCurrentThreadId(void);
// Original six float array owners only: no sample, knot value, or address output.
enum spline_metric_t {
    SPL_ARRAYS,SPL_REQUESTED,SPL_USABLE,SPL_PADDING,SPL_SINGLE_ARRAYS,SPL_SINGLE_PADDING,
    SPL_KNOTS,SPL_POSITION,SPL_ROTATION,SPL_SCALE,SPL_METRICS
};
struct spline_padding_info_t {
    uint32_t v[SPL_METRICS];
};
struct granny_spline_padding_receipt_t {
    uint32_t magic[4],version,size,sequence,status,invalid,owner_thread,events,created,released,live_motions,peak_motions,kind;
    uint32_t live[SPL_METRICS],peak[SPL_METRICS],last[SPL_METRICS];
    uint32_t allocated_lo,allocated_hi,released_lo,released_hi;
};
typedef char spline_padding_width[(sizeof(real32)==4&&sizeof(granny_spline_padding_receipt_t)==200)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile granny_spline_padding_receipt_t duke_granny_spline_padding_receipt={
    {0x454b5544u,0x4c505347u,0x314c4758u,0x54504352u},1,200
};
}
static volatile uint32_t granny_spline_padding_busy;
static bool spline_note_array(spline_padding_info_t &i,const array<real32> &a,uint32_t width,uint32_t kind) {
    const uint32_t count=a.GetCount();
    const real32 *p=a.Begin();
    if(!count)return p==0;
    if(!p||!width||kind<SPL_KNOTS||kind>SPL_SCALE||count%width||count/width<6||count>0xffffffffu/4u)return false;
    const uint32_t requested=count*4u,padding=5u*width*4u;
    const size_t usable=port_block_size(const_cast<real32*>(p));
    if(usable<requested||usable>0xffffffffu||
       (uint64_t)i.v[SPL_REQUESTED]+requested>0xffffffffu||
       (uint64_t)i.v[SPL_USABLE]+usable>0xffffffffu)return false;
    ++i.v[SPL_ARRAYS];++i.v[kind];
    i.v[SPL_REQUESTED]+=requested;i.v[SPL_USABLE]+=(uint32_t)usable;i.v[SPL_PADDING]+=padding;
    if(count/width==6){++i.v[SPL_SINGLE_ARRAYS];i.v[SPL_SINGLE_PADDING]+=padding;}
    return true;
}
static bool spline_collect_padding(spline_padding_info_t &i,const array<real32> *knots,
    const array<real32> &position,const array<real32> &rotation,const array<real32> &scale,
    uint32_t pi,uint32_t ri,uint32_t si) {
    if(pi>=3||ri>=3||si>=3)return false;
    if((uint64_t)knots[pi].GetCount()*3u!=position.GetCount()||
       (uint64_t)knots[ri].GetCount()*4u!=rotation.GetCount()||
       (uint64_t)knots[si].GetCount()*9u!=scale.GetCount())return false;
    for(uint32_t row=0;row<3;++row)if(!spline_note_array(i,knots[row],1,SPL_KNOTS))return false;
    return spline_note_array(i,position,3,SPL_POSITION)&&spline_note_array(i,rotation,4,SPL_ROTATION)&&
           spline_note_array(i,scale,9,SPL_SCALE);
}
static void note_spline_padding(bool create,const array<real32> *knots,
    const array<real32> &position,const array<real32> &rotation,const array<real32> &scale,
    uint32_t pi,uint32_t ri,uint32_t si,uint32_t tid) {
    volatile granny_spline_padding_receipt_t &r=duke_granny_spline_padding_receipt;
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE))return;
    if(__atomic_exchange_n(&granny_spline_padding_busy,1u,__ATOMIC_ACQUIRE)){
        __atomic_fetch_or(&r.invalid,1u,__ATOMIC_RELEASE);return;
    }
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE)){
        __atomic_store_n(&granny_spline_padding_busy,0u,__ATOMIC_RELEASE);return;
    }
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    spline_padding_info_t i={};
    uint32_t bad=0;
    if(!tid||(r.owner_thread&&r.owner_thread!=tid))bad|=2u;
    if(seq>=0xfffffffcu||r.events>=0x7ffffffeu)bad|=16u;
    if(!bad&&!spline_collect_padding(i,knots,position,rotation,scale,pi,ri,si))bad|=4u;
    uint64_t allocated=((uint64_t)r.allocated_hi<<32)|r.allocated_lo;
    uint64_t released=((uint64_t)r.released_hi<<32)|r.released_lo;
    const uint64_t max64=~(uint64_t)0;
    if(create){
        if(r.live_motions==0xffffffffu||allocated>max64-i.v[SPL_USABLE])bad|=8u;
        for(uint32_t m=0;m<SPL_METRICS;++m)if(r.live[m]>0xffffffffu-i.v[m])bad|=8u;
    }else{
        if(!r.live_motions||released>max64-i.v[SPL_USABLE])bad|=8u;
        for(uint32_t m=0;m<SPL_METRICS;++m)if(r.live[m]<i.v[m])bad|=8u;
    }
    if(bad){
        __atomic_fetch_or(&r.invalid,bad,__ATOMIC_RELEASE);
        __atomic_store_n(&granny_spline_padding_busy,0u,__ATOMIC_RELEASE);return;
    }
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    ++r.events;r.owner_thread=tid;r.status=1;r.kind=create?1u:2u;
    if(create){
        ++r.created;++r.live_motions;allocated+=i.v[SPL_USABLE];
        if(r.live_motions>r.peak_motions)r.peak_motions=r.live_motions;
    }else{++r.released;--r.live_motions;released+=i.v[SPL_USABLE];}
    for(uint32_t m=0;m<SPL_METRICS;++m){
        r.last[m]=i.v[m];
        if(create){r.live[m]+=i.v[m];if(r.live[m]>r.peak[m])r.peak[m]=r.live[m];}
        else r.live[m]-=i.v[m];
    }
    r.allocated_lo=(uint32_t)allocated;r.allocated_hi=(uint32_t)(allocated>>32);
    r.released_lo=(uint32_t)released;r.released_hi=(uint32_t)(released>>32);
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
    __atomic_store_n(&granny_spline_padding_busy,0u,__ATOMIC_RELEASE);
}
#endif
