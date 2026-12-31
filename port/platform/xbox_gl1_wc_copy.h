// Packed serial vertex-stage copy; shared pinned PBGL SSE1 implementation.
// Only already-validated disjoint, 16-aligned spans on a real WC destination.
// False means no bytes written: retain the existing ordinary memcpy path.
#ifndef DUKEMP_XBOX_GL1_WC_COPY_H
#define DUKEMP_XBOX_GL1_WC_COPY_H
#include <stddef.h>
#include <stdint.h>
extern "C" void pbgl_aligned_copy(void *dst,const void *src,unsigned len);
static inline bool port_xbox_wc_copy_packed(void *dst,const void *src,size_t n)
{
    if(!dst||!src||n<64u||n>UINT32_MAX)return false;
    const uintptr_t d=(uintptr_t)dst,s=(uintptr_t)src;
    if(((d|s)&15u)||d>UINTPTR_MAX-n||s>UINTPTR_MAX-n||
       (d>=s?d-s<n:s-d<n))return false;
    pbgl_aligned_copy(dst,src,(unsigned)n);
    // PBGL uses MOVNTPS and a scalar tail; publish neither until both
    // are complete. Caller retains its existing prior GPU completion.
    __asm__ volatile("sfence":::"memory");
    return true;
}
#endif
