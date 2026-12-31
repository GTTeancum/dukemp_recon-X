// Pure bounded stage-epoch arithmetic. No allocation, GPU call or source data.
#ifndef DUKEMP_XBOX_GL1_STAGE_EPOCH_H
#define DUKEMP_XBOX_GL1_STAGE_EPOCH_H
#include <stddef.h>
#include <stdint.h>

enum class duke_gl1_epoch_action : unsigned {
    append=1, fence=2, grow=3
};
struct duke_gl1_epoch_plan_t {
    duke_gl1_epoch_action action;
    size_t base, next;
};

// Original packed stage bytes are a nonzero multiple of 16.
// A 64-byte epoch boundary is conservative padding only; no new backing.
static constexpr bool duke_gl1_epoch_span(size_t bytes,size_t &span) {
    if(!bytes||(bytes&15u)||bytes>SIZE_MAX-63u)return false;
    span=(bytes+63u)&~size_t(63u);
    return true;
}

// Call only after genuine completion (or first fenced growth). If padding
// alone cannot fit, the original bytes still fit; exhaust this epoch.
static constexpr bool duke_gl1_epoch_after_fence(size_t capacity,size_t bytes,
                                                 size_t &next) {
    size_t span=0;
    if(!duke_gl1_epoch_span(bytes,span)||bytes>capacity)return false;
    next=span<=capacity?span:capacity;
    return true;
}

// Capacity is the actual checked owner extent, not the entire shared page.
// Watermark is the existing logical arena_size. Cursor is zero only after
// genuine completion/new owner, or capacity when this epoch is exhausted.
// No output mutation on invalid input. A grow plan has no usable offset
// until the unchanged fenced allocator path actually succeeds.
static constexpr bool duke_gl1_plan_epoch(size_t capacity,size_t watermark,
        size_t cursor,size_t bytes,duke_gl1_epoch_plan_t &out) {
    size_t span=0;
    if(!duke_gl1_epoch_span(bytes,span)||watermark>capacity||
       (!capacity&&watermark)||(!watermark&&capacity)||(watermark&15u)||
       cursor>capacity||(cursor!=capacity&&(cursor&63u)))return false;
    if(bytes>watermark) {
        out={duke_gl1_epoch_action::grow,0,0};
        return true;
    }
    if(span<=capacity-cursor) {
        out={duke_gl1_epoch_action::append,cursor,cursor+span};
        return true;
    }
    size_t next=0;
    if(!duke_gl1_epoch_after_fence(capacity,bytes,next))return false;
    out={duke_gl1_epoch_action::fence,0,next};
    return true;
}
#endif
