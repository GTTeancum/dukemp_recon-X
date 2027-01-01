#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_SPLINE_CONSTANT_MEASURE) && DUKEMP_XBOX_GRANNY_SPLINE_CONSTANT_MEASURE
#include <stdint.h>
#include <string.h>
#include "port.h"
extern "C" unsigned long GetCurrentThreadId(void);
// Cumulative original constructor-complete logical cohorts, not a live
// estimate after any destructor has started. No text, samples or pointers.
enum spline_constant_metric_t {
    SC_EMPTY, SC_ARRAYS, SC_ROWS, SC_REQUESTED, SC_USABLE, SC_SINGLE,
    SC_CONST_ARRAYS, SC_CONST_ROWS, SC_CONST_REQUESTED, SC_CONST_USABLE,
    SC_LOGICAL_SAVE, SC_NUM
};
struct spline_constant_event_t { uint32_t v[3][SC_NUM]; };
struct granny_spline_constant_receipt_t {
    uint32_t magic[4], version, size, sequence, status, invalid, owner_thread,
        events, constructed, destroy_started, kind, stage;
    uint32_t total[3][SC_NUM];
};
typedef char spline_constant_layout[(sizeof(real32)==4&&sizeof(granny_spline_constant_receipt_t)==192)?1:-1];
#if defined(DUKEMP_XBOX_GRANNY_SPLINE_COMPACT_ROTATIONS) && DUKEMP_XBOX_GRANNY_SPLINE_COMPACT_ROTATIONS
static const uint32_t spline_rotation_padding = 0, spline_stage = 2;
#else
static const uint32_t spline_rotation_padding = 5, spline_stage = 1;
#endif
extern "C" {
__attribute__((aligned(16))) volatile granny_spline_constant_receipt_t duke_granny_spline_constant_receipt = {
    {0x454b5544u,0x43534347u,0x314c4358u,0x54504352u},1,192
};
}
static volatile uint32_t spline_constant_busy;
static bool spline_constant_channel(uint32_t *m, const array<real32> &k,
    const array<real32> &a, uint32_t width, uint32_t padding) {
    const uint32_t kc=k.GetCount(), ac=a.GetCount();
    const real32 *p=a.Begin();
    if(!kc) {
        if(k.Begin()||ac||p)return false;
        m[SC_EMPTY]=1;return true;
    }
    if(kc<4||!k.Begin()||!p||!width||(padding!=0&&padding!=5))return false;
    const uint32_t n=kc-3;
    const uint64_t expect=((uint64_t)n+padding)*width;
    if(expect!=ac||expect>0xffffffffu/4u)return false;
    const uint32_t requested=ac*4u;
    const size_t usable=port_block_size(const_cast<real32*>(p));
    if(usable<requested||usable>0xffffffffu)return false;
    m[SC_ARRAYS]=1;m[SC_ROWS]=n;m[SC_REQUESTED]=requested;m[SC_USABLE]=(uint32_t)usable;
    if(n==1){m[SC_SINGLE]=1;return true;}
    const real32 *first=p+(padding?3u*width:0u);
    for(uint32_t j=1;j<n;++j)
        if(memcmp(first,first+j*width,width*sizeof(real32)))return true;
    m[SC_CONST_ARRAYS]=1;m[SC_CONST_ROWS]=n;m[SC_CONST_REQUESTED]=requested;
    m[SC_CONST_USABLE]=(uint32_t)usable;
    // Beyond fully compact logical storage, excluding any old rotation padding.
    m[SC_LOGICAL_SAVE]=(n-1u)*width*4u;
    return true;
}
static void note_spline_constant(bool create,const array<real32> *knots,
    const array<real32> &position,const array<real32> &rotation,const array<real32> &scale,
    uint32_t pi,uint32_t ri,uint32_t si,uint32_t tid) {
    volatile granny_spline_constant_receipt_t &r=duke_granny_spline_constant_receipt;
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE))return;
    if(__atomic_exchange_n(&spline_constant_busy,1u,__ATOMIC_ACQUIRE)){
        __atomic_fetch_or(&r.invalid,1u,__ATOMIC_RELEASE);return;
    }
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE)){
        __atomic_store_n(&spline_constant_busy,0u,__ATOMIC_RELEASE);return;
    }
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    spline_constant_event_t e={};
    uint32_t bad=0;
    if(!tid||(r.owner_thread&&r.owner_thread!=tid))bad|=2u;
    if(seq>=0xfffffffcu||r.events>=0x7ffffffeu)bad|=8u;
    if(create) {
        if(!bad&&(pi>=3||ri>=3||si>=3||
            !spline_constant_channel(e.v[0],knots[pi],position,3,0)||
            !spline_constant_channel(e.v[1],knots[ri],rotation,4,spline_rotation_padding)||
            !spline_constant_channel(e.v[2],knots[si],scale,9,0)))bad|=4u;
        if(r.constructed==0xffffffffu)bad|=8u;
        for(uint32_t c=0;c<3;++c)for(uint32_t j=0;j<SC_NUM;++j) {
            if(r.total[c][j]>0xffffffffu-e.v[c][j])bad|=8u;
        }
    } else if(r.destroy_started>=r.constructed)bad|=16u;
    if(bad){
        __atomic_fetch_or(&r.invalid,bad,__ATOMIC_RELEASE);
        __atomic_store_n(&spline_constant_busy,0u,__ATOMIC_RELEASE);return;
    }
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    ++r.events;r.owner_thread=tid;r.status=1;r.stage=spline_stage;r.kind=create?1u:2u;
    if(create){
        ++r.constructed;
        for(uint32_t c=0;c<3;++c)for(uint32_t j=0;j<SC_NUM;++j)r.total[c][j]+=e.v[c][j];
    }else ++r.destroy_started;
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
    __atomic_store_n(&spline_constant_busy,0u,__ATOMIC_RELEASE);
}
#endif
