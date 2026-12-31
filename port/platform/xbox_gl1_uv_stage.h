#ifndef DUKEMP_XBOX_GL1_UV_STAGE_H
#define DUKEMP_XBOX_GL1_UV_STAGE_H
#include <stddef.h>
#include <stdint.h>

// Pure per-draw layout. Never inspect source bytes or cache a prior draw.
// Only exact equal UV views may share a packed region.
struct duke_gl1_uv_plan_t {
    size_t offsets[7], bytes;
    unsigned owner[7];
};
template<class A>
static inline bool duke_gl1_uv_stage_plan(const A (&a)[7],unsigned first,
                                          unsigned count,duke_gl1_uv_plan_t &out) {
    if(!count||count>65536u||first>65536u-count||!a[0].enabled)return false;
    duke_gl1_uv_plan_t p={};
    for(unsigned i=0;i<7;++i) {
        p.offsets[i]=p.bytes;
        p.owner[i]=i;
        if(!a[i].enabled)continue;
        // Same extent checks as the original stage loop, for every enabled
        // array, even when it might share a different array's packed bytes.
        if(!a[i].p||!a[i].bytes||!a[i].stride||
           (size_t)(first+count-1)>(SIZE_MAX-a[i].bytes)/a[i].stride||
           (uintptr_t)a[i].p>UINTPTR_MAX-((size_t)(first+count-1)*a[i].stride+a[i].bytes))
            return false;
        if(i>=3&&a[i].bytes==8u) {
            for(unsigned j=3;j<i;++j) {
                if(a[j].enabled&&a[j].bytes==8u&&a[j].stride==a[i].stride&&a[j].p==a[i].p) {
                    p.owner[i]=p.owner[j];
                    p.offsets[i]=p.offsets[j];
                    break;
                }
            }
        }
        if(p.owner[i]!=i)continue;
        if(a[i].bytes>(SIZE_MAX-15u)/count)return false;
        const size_t span=((size_t)count*a[i].bytes+15u)&~(size_t)15u;
        if(span>SIZE_MAX-p.bytes)return false;
        p.bytes+=span;
    }
    out=p;
    return true;
}
#endif
