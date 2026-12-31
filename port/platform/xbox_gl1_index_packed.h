// Exact optional unsigned index span reduction for already-validated bytes.
// SSE1/MMX is available on Pentium III; no SSE2 and no extra source reads.
// Caller supplies a nonzero multiple of four little-endian uint16 indices.
#ifndef DUKEMP_XBOX_GL1_INDEX_PACKED_H
#define DUKEMP_XBOX_GL1_INDEX_PACKED_H
#include <stdint.h>
#if !defined(__SSE__) || !defined(__MMX__)
#error "packed index span requires SSE1 and MMX"
#endif
static inline int duke_gl1_index_span_packed4(const unsigned char *p,uint32_t n,
                                              uint32_t *lo,uint32_t *hi)
{
    if(!p||!lo||!hi||lo==hi||n<4u||(n&3u)||n>262144u||
       (uintptr_t)p>UINTPTR_MAX-(uintptr_t)(2u*n))return 0;
    uint32_t groups=n/4u,minv,maxv;
    // XOR with 0x8000 maps unsigned order to signed 16-bit order.
    // MMX min/max then reduce the four lane extrema. Low-lane reduction
    // uses only its four original lanes; shifted upper zeros are immaterial.
    __asm__ volatile(
        "pcmpeqw %%mm0, %%mm0\n\t"
        "psrlw $1, %%mm0\n\t"
        "pcmpeqw %%mm2, %%mm2\n\t"
        "psllw $15, %%mm2\n\t"
        "movq %%mm2, %%mm1\n\t"
        "1:\n\t"
        "movq (%[src]), %%mm3\n\t"
        "pxor %%mm2, %%mm3\n\t"
        "pminsw %%mm3, %%mm0\n\t"
        "pmaxsw %%mm3, %%mm1\n\t"
        "add $8, %[src]\n\t"
        "dec %[groups]\n\t"
        "jnz 1b\n\t"
        "movq %%mm0, %%mm3\n\t"
        "psrlq $32, %%mm3\n\t"
        "pminsw %%mm3, %%mm0\n\t"
        "movq %%mm0, %%mm3\n\t"
        "psrlq $16, %%mm3\n\t"
        "pminsw %%mm3, %%mm0\n\t"
        "movq %%mm1, %%mm3\n\t"
        "psrlq $32, %%mm3\n\t"
        "pmaxsw %%mm3, %%mm1\n\t"
        "movq %%mm1, %%mm3\n\t"
        "psrlq $16, %%mm3\n\t"
        "pmaxsw %%mm3, %%mm1\n\t"
        "pxor %%mm2, %%mm0\n\t"
        "pxor %%mm2, %%mm1\n\t"
        "movd %%mm0, %[lo]\n\t"
        "movd %%mm1, %[hi]\n\t"
        "emms"
        : [src]"+&r"(p),[groups]"+&r"(groups),[lo]"=&r"(minv),[hi]"=&r"(maxv)
        :
        : "mm0","mm1","mm2","mm3","cc","memory","st","st(1)","st(2)","st(3)",
          "st(4)","st(5)","st(6)","st(7)");
    *lo=minv&65535u;*hi=maxv&65535u;return 1;
}
#endif
