#ifndef DUKEMP_XBOX_SOURCE_PHASE_PROGRESS_H
#define DUKEMP_XBOX_SOURCE_PHASE_PROGRESS_H
#include <stdint.h>
#include "xbox_memory.h"
extern "C" unsigned long GetCurrentThreadId(void);
// Independent same-thread numeric source progress. A stable active phase
// is an actual call boundary, not a completion, game state, or attribution.
struct source_phase_progress_t {
    uint32_t magic[4],version,size,sequence,status,invalid,thread,events,depth,peak_depth,top,
        entered,returned,samples,sample_event,sample_phase,sample_edge,sample_valid,sample_errors,
        total_pages,available_pages,page_bytes,min_available;
    uint32_t path[16],enter[16],leave[16];
};
typedef char source_phase_width[(sizeof(source_phase_progress_t)==296)?1:-1];
static void source_phase_bad(volatile source_phase_progress_t&r,uint32_t bit){
    __atomic_fetch_or(&r.invalid,bit,__ATOMIC_RELEASE);
}
static void source_phase_note(volatile source_phase_progress_t&r,volatile uint32_t &busy,
        uint32_t phase,bool entering,bool memory){
    if(__atomic_exchange_n(&busy,1u,__ATOMIC_ACQUIRE)){source_phase_bad(r,1u);return;}
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE)){__atomic_store_n(&busy,0u,__ATOMIC_RELEASE);return;}
    const uint32_t tid=(uint32_t)GetCurrentThreadId(),d=r.depth,seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    uint32_t bad=0;
    if(!tid||(r.thread&&r.thread!=tid))bad|=2u;
    if(!phase||phase>=16u||d>16u||(entering?d>=16u:(!d||r.path[d-1]!=phase))||
       r.top!=(d&&d<=16u?r.path[d-1]:0u)||(!d&&phase!=1u))bad|=4u;
    if(seq>=0xfffffff8u||(uint64_t)r.events+r.samples!=seq/2u||(seq&1u)||
       (uint64_t)r.entered+r.returned!=r.events||r.entered<r.returned||r.entered-r.returned!=d||
       r.events==0xffffffffu||(memory&&r.samples==0xffffffffu))bad|=8u;
    if(bad){source_phase_bad(r,bad);__atomic_store_n(&busy,0u,__ATOMIC_RELEASE);return;}
    __atomic_store_n(&r.sequence,seq+1u,__ATOMIC_SEQ_CST);
    r.thread=tid;++r.events;
    if(entering){++r.entered;++r.enter[phase];r.path[d]=phase;r.depth=d+1u;}
    else {++r.returned;++r.leave[phase];r.path[d-1]=0;r.depth=d-1u;}
    if(r.depth>r.peak_depth)r.peak_depth=r.depth;
    r.top=r.depth?r.path[r.depth-1]:0;r.status=r.depth?1u:2u;
    __atomic_store_n(&r.sequence,seq+2u,__ATOMIC_RELEASE);
    // Commit source edge first. A sample is a separate completed API query;
    // its event serial identifies the actual edge, and stale samples remain
    // explicitly distinguishable even if the query or next source call holds.
    if(memory){
        port_xbox_memory_t info={};
        const bool ok=port_xbox_memory_info(&info)&&info.total_pages&&info.page_bytes==4096u&&
            info.available_pages<=info.total_pages;
        __atomic_store_n(&r.sequence,seq+3u,__ATOMIC_SEQ_CST);
        ++r.samples;r.sample_event=r.events;r.sample_phase=phase;r.sample_edge=entering?1u:2u;r.sample_valid=ok;
        if(ok){r.total_pages=info.total_pages;r.available_pages=info.available_pages;r.page_bytes=info.page_bytes;
            if(r.samples-r.sample_errors==1u||info.available_pages<r.min_available)r.min_available=info.available_pages;
        }else{++r.sample_errors;r.total_pages=r.available_pages=r.page_bytes=0;}
        __atomic_store_n(&r.sequence,seq+4u,__ATOMIC_RELEASE);
    }
    __atomic_store_n(&busy,0u,__ATOMIC_RELEASE);
}
#define SOURCE_PHASE_DEFINE(name,magicword) \
    extern "C" { __attribute__((aligned(16))) volatile source_phase_progress_t name={ \
        {0x454b5544u,magicword,0x314c4758u,0x54504352u},1,296 \
    }; } \
    static volatile uint32_t source_phase_busy; \
    static void source_phase_enter(unsigned phase,bool sample=false){source_phase_note(name,source_phase_busy,phase,true,sample);} \
    static void source_phase_leave(unsigned phase,bool sample=false){source_phase_note(name,source_phase_busy,phase,false,sample);}
#endif
