#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_SPLINE_KNOT_ROWS_MEASURE) && DUKEMP_XBOX_GRANNY_SPLINE_KNOT_ROWS_MEASURE
#include <stdint.h>
#include <string.h>
#include "port.h"
extern "C" unsigned long GetCurrentThreadId(void);
// Three actual compact knot owners after the ordinary constructor. Row0
// always remains needed for duration. No values/pointers in the receipt.
enum spline_knot_metric_t {
    SK_PRESENT,SK_REQUESTED,SK_USABLE,SK_LOGICAL,SK_SELECTED,
    SK_UNUSED,SK_UNUSED_REQUESTED,SK_UNUSED_USABLE,
    SK_DUPLICATE,SK_DUPLICATE_REQUESTED,SK_DUPLICATE_USABLE,SK_NUM
};
struct spline_knot_event_t { uint32_t v[3][SK_NUM]; };
struct granny_spline_knot_receipt_t {
    uint32_t magic[4],version,size,sequence,status,invalid,owner_thread,
        events,constructed,destroy_started,kind,eligible_motions;
    uint32_t total[3][SK_NUM];
};
typedef char spline_knot_layout[(sizeof(real32)==4&&sizeof(granny_spline_knot_receipt_t)==192)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile granny_spline_knot_receipt_t duke_granny_spline_knot_receipt = {
    {0x454b5544u,0x4e4b5347u,0x314c4758u,0x54504352u},1,192
};
}
static volatile uint32_t spline_knot_busy;
static bool spline_knot_classify(spline_knot_event_t &e,const array<real32> *knots,
    uint32_t pi,uint32_t ri,uint32_t si) {
    if(pi>=3||ri>=3||si>=3)return false;
    const uint32_t selected=1u|(1u<<pi)|(1u<<ri)|(1u<<si);
    uint32_t canonical[3]={0,1,2};
    for(uint32_t row=0;row<3;++row){
        uint32_t *m=e.v[row];
        const uint32_t count=knots[row].GetCount();
        const real32 *p=knots[row].Begin();
        if(!count){if(p)return false;continue;}
        if(count<4||count>0xffffffffu/4u||!p)return false;
        const uint32_t requested=count*4u;
        const size_t usable=port_block_size(const_cast<real32*>(p));
        if(usable<requested||usable>0xffffffffu)return false;
        m[SK_PRESENT]=1;m[SK_REQUESTED]=requested;m[SK_USABLE]=(uint32_t)usable;m[SK_LOGICAL]=count-3;
        if(!(selected&(1u<<row))){
            m[SK_UNUSED]=1;m[SK_UNUSED_REQUESTED]=requested;m[SK_UNUSED_USABLE]=(uint32_t)usable;
            continue;
        }
        m[SK_SELECTED]=1;
        // Compare only earlier selected surviving owners of equal extent.
        // An unselected earlier owner is never promoted just to deduplicate.
        for(uint32_t previous=0;previous<row;++previous){
            if(!(selected&(1u<<previous))||canonical[previous]!=previous||
               knots[previous].GetCount()!=count)continue;
            if(!memcmp(knots[previous].Begin(),p,requested)){
                canonical[row]=previous;
                m[SK_DUPLICATE]=1;m[SK_DUPLICATE_REQUESTED]=requested;m[SK_DUPLICATE_USABLE]=(uint32_t)usable;
                break;
            }
        }
    }
    return true;
}
static void note_spline_knot_rows(bool create,const array<real32> *knots,
    uint32_t pi,uint32_t ri,uint32_t si,uint32_t tid) {
    volatile granny_spline_knot_receipt_t &r=duke_granny_spline_knot_receipt;
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE))return;
    if(__atomic_exchange_n(&spline_knot_busy,1u,__ATOMIC_ACQUIRE)){
        __atomic_fetch_or(&r.invalid,1u,__ATOMIC_RELEASE);return;
    }
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE)){
        __atomic_store_n(&spline_knot_busy,0u,__ATOMIC_RELEASE);return;
    }
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    spline_knot_event_t e={};
    uint32_t bad=0;
    bool eligible=false;
    if(!tid||(r.owner_thread&&r.owner_thread!=tid))bad|=2u;
    if(seq>=0xfffffffcu||r.events>=0x7ffffffeu)bad|=8u;
    if(create){
        if(!bad&&!spline_knot_classify(e,knots,pi,ri,si))bad|=4u;
        if(r.constructed==0xffffffffu)bad|=8u;
        for(uint32_t c=0;c<3;++c){
            if(e.v[c][SK_UNUSED]||e.v[c][SK_DUPLICATE])eligible=true;
            for(uint32_t j=0;j<SK_NUM;++j)if(r.total[c][j]>0xffffffffu-e.v[c][j])bad|=8u;
        }
        if(eligible&&r.eligible_motions==0xffffffffu)bad|=8u;
    }else if(r.destroy_started>=r.constructed)bad|=16u;
    if(bad){
        __atomic_fetch_or(&r.invalid,bad,__ATOMIC_RELEASE);
        __atomic_store_n(&spline_knot_busy,0u,__ATOMIC_RELEASE);return;
    }
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    ++r.events;r.owner_thread=tid;r.status=1;r.kind=create?1u:2u;
    if(create){
        ++r.constructed;
        if(eligible)++r.eligible_motions;
        for(uint32_t c=0;c<3;++c)for(uint32_t j=0;j<SK_NUM;++j)r.total[c][j]+=e.v[c][j];
    }else ++r.destroy_started;
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
    __atomic_store_n(&spline_knot_busy,0u,__ATOMIC_RELEASE);
}
#endif
