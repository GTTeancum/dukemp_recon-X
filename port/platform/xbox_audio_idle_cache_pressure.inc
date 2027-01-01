// Optional idle worker pressure eviction through the existing decoded-cache owner.
#include "xbox_memory.h"
struct idle_cache_pressure_t {
    uint32_t magic[4],version,size,sequence,status,reason,samples,attempts,completed,
      retired_lo,retired_hi,eligible_count,eligible_bytes,selected_bytes,kept_before,kept_after,
      free_before,free_after,total_pages,active,disabled,idle_calls;
};
static_assert(sizeof(idle_cache_pressure_t)==100,"idle cache pressure receipt");
extern "C" {alignas(16) volatile idle_cache_pressure_t duke_xbox_idle_cache_pressure_receipt={
    {0x454b5544,0x50434449,0x314c4758,0x54504352},1,sizeof(idle_cache_pressure_t)
};}
static uint32_t icp_seq,icp_calls,icp_samples,icp_attempts,icp_completed,icp_pause;
static uint64_t icp_retired;
static bool icp_active,icp_disabled;
// Separate tighter pressure-band A/B. Absent or zero retains the qualified
// 512/768 policy exactly; original begin() and eligibility are unchanged.
#if defined(DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE_TIGHT) && DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE_TIGHT
#if DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE_TIGHT != 1
#error "invalid decoded idle pressure band candidate"
#endif
static constexpr uint32_t icp_enter_pages=128u,icp_leave_pages=256u;
#else
static constexpr uint32_t icp_enter_pages=512u,icp_leave_pages=768u;
#endif
struct idle_cache_choice {
    port_sound_t *sound;const void *file;short *data;
    int encoded_size,kept_before;
    uint32_t bytes,eligible_count,eligible_bytes,total_pages,free_before;
};
static bool icp_pages(port_xbox_memory_t &m) {
    return port_xbox_memory_info(&m)&&m.total_pages==16384u&&m.page_bytes==4096u&&m.available_pages<=m.total_pages;
}
static bool icp_bytes(const port_sound_t *s,uint32_t &bytes) {
    if(!s||s->frames<=0||s->channels<1||s->channels>2)return false;
    const uint64_t n=(uint64_t)(unsigned)s->frames*(unsigned)s->channels*sizeof(short);
    if(n>0x7fffffffu)return false;
    bytes=(uint32_t)n;return true;
}
static void icp_publish(const idle_cache_choice &c,unsigned status,unsigned reason,uint32_t free_after) {
    volatile auto&r=duke_xbox_idle_cache_pressure_receipt;
    __atomic_store_n(&r.sequence,++icp_seq,__ATOMIC_SEQ_CST);
    r.status=status;r.reason=reason;r.samples=++icp_samples;r.attempts=icp_attempts;r.completed=icp_completed;
    r.retired_lo=(uint32_t)icp_retired;r.retired_hi=(uint32_t)(icp_retired>>32);
    r.eligible_count=c.eligible_count;r.eligible_bytes=c.eligible_bytes;r.selected_bytes=c.bytes;
    r.kept_before=c.kept_before>=0?(uint32_t)c.kept_before:0;r.kept_after=kept>=0?(uint32_t)kept:0;
    r.free_before=c.free_before;r.free_after=free_after;r.total_pages=c.total_pages;
    r.active=icp_active;r.disabled=icp_disabled;r.idle_calls=icp_calls;
    __atomic_store_n(&r.sequence,++icp_seq,__ATOMIC_RELEASE);
}
static void icp_fail(const idle_cache_choice &c,unsigned reason,uint32_t pages=0) {
    icp_disabled=true;icp_active=false;icp_publish(c,4u,reason,pages);
}
// Called only by real worker, after take() and hungry()==nullptr, while
// the existing mixer lock is held. No new owner, order, signal or decoder call.
static __attribute__((noinline)) idle_cache_choice icp_choose() {
    idle_cache_choice c={};++icp_calls;
    if(icp_disabled)return c;
    if(icp_pause){--icp_pause;return c;}
    icp_pause=7u;
    port_xbox_memory_t m;
    if(!icp_pages(m)){icp_fail(c,1u);return c;}
    c.total_pages=m.total_pages;c.free_before=m.available_pages;c.kept_before=kept;
    if(m.available_pages>=icp_leave_pages){
        if(icp_active){icp_active=false;icp_publish(c,1u,2u,m.available_pages);}
        return c;
    }
    if(!icp_active&&m.available_pages>=icp_enter_pages)return c;
    icp_active=true;
    if(kept<0){icp_fail(c,3u,m.available_pages);return idle_cache_choice{};}
    unsigned walked=0;port_sound_t *oldest=0;
    // Exact existing begin() LRU eligibility and ordering. No live voice,
    // decoded-only WAV, encoded file owner or source reference is retired.
    for(port_sound_t *o=sounds;o;o=o->next){
        if(++walked>4096u){icp_fail(c,3u,m.available_pages);return idle_cache_choice{};}
        if(o->file&&o->all.data&&!o->voices){
            uint32_t n=0;
            if(!icp_bytes(o,n)||n>(uint32_t)kept||n>(uint32_t)kept-c.eligible_bytes){
                icp_fail(c,3u,m.available_pages);return idle_cache_choice{};
            }
            ++c.eligible_count;c.eligible_bytes+=n;
            if(!oldest||o->used<oldest->used)oldest=o;
        }
    }
    if(!oldest){icp_publish(c,1u,4u,m.available_pages);return c;}
    c.sound=oldest;c.file=oldest->file;c.data=oldest->all.data;c.encoded_size=oldest->size;
    if(!icp_bytes(oldest,c.bytes)||icp_attempts==0xffffffffu){
        icp_fail(c,3u,m.available_pages);return idle_cache_choice{};
    }
    ++icp_attempts;icp_publish(c,2u,0,0);return c;
}
// Same sole worker after the original unlock. Main can enqueue orders, but
// only this worker executes take(); the mixer has no voice referencing s.
static __attribute__((noinline)) void icp_retire(const idle_cache_choice &c) {
    if(!c.sound)return;
    port_sound_t *s=c.sound;uint32_t bytes=0;
    if(icp_disabled||!s->file||s->file!=c.file||s->size!=c.encoded_size||!s->all.data||s->all.data!=c.data||
       s->voices||!icp_bytes(s,bytes)||bytes!=c.bytes||kept!=c.kept_before||bytes>(uint32_t)kept){
        icp_fail(c,5u);return;
    }
    // The original existing cache-release routine, already used by begin().
    forget_data(s);
    if(s->all.data||s->all.ogg||s->all.room||s->all.start||s->all.count||
       s->file!=c.file||s->size!=c.encoded_size||s->voices||kept!=c.kept_before-(int)c.bytes){
        icp_fail(c,6u);return;
    }
    ++icp_completed;icp_retired+=c.bytes;
    port_xbox_memory_t after;
    if(!icp_pages(after)||after.total_pages!=c.total_pages){icp_fail(c,1u);return;}
    icp_publish(c,3u,0,after.available_pages);
}
