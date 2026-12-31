// Xbox S16 output conversion for the already-clamped shared float mixer.
// No resampling, gain, channel, playback or decoded-data lifecycle change.
// SSE1 + MMX only (Pentium III); caller guarantees finite [-1,1] inputs,
// as the existing SDL_clamp expression does, including its NaN behavior.
#ifndef DUKEMP_XBOX_AUDIO_S16_PACKED_H
#define DUKEMP_XBOX_AUDIO_S16_PACKED_H
#include <stddef.h>
#include <stdint.h>
#if !defined(__SSE__) || !defined(__MMX__)
#error "packed native conversion requires SSE1 and MMX"
#endif
static inline int16_t port_xbox_audio_s16_scalar(float value)
{
    const float scaled=value*32768.f;
    return (int16_t)(scaled>=32767.f?32767:scaled<=-32768.f?-32768:(int)scaled);
}
// Input/output are separate owner spans, naturally aligned for their types.
static inline void port_xbox_audio_s16_packed(const float *in,int16_t *out,size_t n)
{
    if(!n)return;
    const size_t bulk=n&~size_t(3);
    if(bulk) {
        const float *src=in;
        int16_t *dst=out;
        size_t groups=bulk/4;
        alignas(16) static const float scale[4]={32768.f,32768.f,32768.f,32768.f};
        // Pinned Clang's MMX intrinsic wrappers demand SSE2. These actual
        // Pentium III opcodes do not. One bounded asm owns all MMX use, no
        // intervening compiler-generated calls/x87, and EMMS before exit.
        __asm__ volatile(
            "1:\n\t"
            "movups (%[src]), %%xmm0\n\t"
            "mulps %[scale], %%xmm0\n\t"
            "cvttps2pi %%xmm0, %%mm0\n\t"
            "movhlps %%xmm0, %%xmm0\n\t"
            "cvttps2pi %%xmm0, %%mm1\n\t"
            "packssdw %%mm1, %%mm0\n\t"
            "movq %%mm0, (%[dst])\n\t"
            "add $16, %[src]\n\t"
            "add $8, %[dst]\n\t"
            "dec %[groups]\n\t"
            "jnz 1b\n\t"
            "emms"
            : [src]"+&r"(src),[dst]"+&r"(dst),[groups]"+&r"(groups)
            : [scale]"m"(scale)
            : "xmm0","mm0","mm1","cc","memory","st","st(1)","st(2)","st(3)",
              "st(4)","st(5)","st(6)","st(7)");
    }
    const size_t tail=n&3u;
    if(tail)out[bulk]=port_xbox_audio_s16_scalar(in[bulk]);
    if(tail>1)out[bulk+1]=port_xbox_audio_s16_scalar(in[bulk+1]);
    if(tail>2)out[bulk+2]=port_xbox_audio_s16_scalar(in[bulk+2]);
}
#endif
