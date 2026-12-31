#ifndef DUKEMP_XBOX_REND_CACHE_MEASURE_H
#define DUKEMP_XBOX_REND_CACHE_MEASURE_H
#include <stdint.h>

// Numeric source cursor only: no storage, pointer or byte ownership.
struct port_rend_cache_measure_t {
    uint32_t live,creates,closes,accepted,rejected,resets,growths,
        capacity,backing,usable,used,peak_rounded,frame_peak,last_frame_peak,
        exceeded,pending_growth,last_reject_used,last_reject_raw;
};
static inline uint32_t port_rend_cache_backing(uint32_t n) {
    return n && n<=0x7ffffff8u ? (n+7u)&~7u : 0u;
}
static inline bool port_rend_cache_measure_valid(const port_rend_cache_measure_t &s) {
    if(s.live>1u || s.creates<s.closes || s.creates-s.closes!=s.live ||
       s.exceeded>1u || s.pending_growth>1u || s.used>s.backing ||
       s.frame_peak<s.used || s.peak_rounded<s.frame_peak ||
       s.peak_rounded<s.last_frame_peak)return false;
    if(s.creates && (!s.backing || s.backing!=port_rend_cache_backing(s.capacity) ||
       s.usable<s.backing))return false;
    if(s.pending_growth && (!s.live || s.used || s.frame_peak || s.exceeded))return false;
    return true;
}
static inline bool port_rend_cache_init_sample(port_rend_cache_measure_t &s,
        uint32_t capacity,uint32_t usable) {
    uint32_t backing=port_rend_cache_backing(capacity);
    if(!port_rend_cache_measure_valid(s)||s.live||!backing||usable<backing||
        s.creates==0xffffffffu)return false;
    port_rend_cache_measure_t n=s;++n.creates;n.live=1;
    n.capacity=capacity;n.backing=backing;n.usable=usable;n.used=0;
    n.peak_rounded=n.frame_peak=n.last_frame_peak=0;
    n.exceeded=n.pending_growth=n.last_reject_used=n.last_reject_raw=0;
    s=n;return true;
}
static inline bool port_rend_cache_range_sample(port_rend_cache_measure_t &s,
        uint32_t capacity,uint32_t used,uint32_t raw,uint32_t result,bool accepted) {
    if(!port_rend_cache_measure_valid(s)||!s.live||s.pending_growth||
       capacity!=s.capacity||used!=s.used||raw>0x7fffffffu)return false;
    // Same short-circuit source test. Odd logical capacity may leave rounded
    // cursor beyond logical capacity, but never beyond backing.
    bool fits=used<=capacity && raw<=capacity-used;
    if(fits!=accepted)return false;
    port_rend_cache_measure_t n=s;
    if(accepted) {
        if(n.accepted==0xffffffffu || result!=used+((raw+7u)&~7u) ||
           result>n.backing)return false;
        ++n.accepted;n.used=result;
        if(result>n.frame_peak)n.frame_peak=result;
        if(result>n.peak_rounded)n.peak_rounded=result;
    } else {
        if(n.rejected==0xffffffffu || result!=used)return false;
        ++n.rejected;n.exceeded=1;
        n.last_reject_used=used;n.last_reject_raw=raw;
    }
    if(!port_rend_cache_measure_valid(n))return false;
    s=n;return true;
}
static inline bool port_rend_cache_reset_sample(port_rend_cache_measure_t &s,
        uint32_t capacity,uint32_t used,bool exceeded) {
    if(!port_rend_cache_measure_valid(s)||!s.live||s.pending_growth||
       capacity!=s.capacity||used!=s.used||uint32_t(exceeded)!=s.exceeded||
       s.resets==0xffffffffu)return false;
    port_rend_cache_measure_t n=s;++n.resets;
    n.last_frame_peak=n.frame_peak;n.used=n.frame_peak=0;
    n.pending_growth=uint32_t(exceeded);n.exceeded=0;
    s=n;return true;
}
static inline bool port_rend_cache_growth_sample(port_rend_cache_measure_t &s,
        uint32_t new_capacity,uint32_t usable) {
    if(!port_rend_cache_measure_valid(s)||!s.live||!s.pending_growth||
       s.capacity>0xffffffffu/3u||new_capacity!=s.capacity*3u/2u||
       s.growths==0xffffffffu)return false;
    uint32_t backing=port_rend_cache_backing(new_capacity);
    if(!backing||usable<backing)return false;
    port_rend_cache_measure_t n=s;++n.growths;
    n.capacity=new_capacity;n.backing=backing;n.usable=usable;n.pending_growth=0;
    s=n;return true;
}
static inline bool port_rend_cache_close_sample(port_rend_cache_measure_t &s) {
    if(!port_rend_cache_measure_valid(s)||!s.live||s.pending_growth||
       s.closes==0xffffffffu)return false;
    ++s.closes;s.live=0;return true;
}
#endif
