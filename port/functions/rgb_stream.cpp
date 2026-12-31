// unit: src/p3shared/rgb_stream.cpp
// replaces: void __fastcall default_rgb_stream_add(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
// Port: four colors at a time, as the original does with MMX (rgb_stream_add_mmx).
#include <string.h>
#include "vectors.h"
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_RGB_STREAM_MMX) && DUKEMP_XBOX_RGB_STREAM_MMX
// A complete group reads all 16 bytes of each present input before writing.
// MOVQ permits ordinary four-byte-aligned color arrays on this target.
#define XRGB_LOAD_A "movq (%[a]),%%mm0\n\tmovq 8(%[a]),%%mm1\n\t"
#define XRGB_LOAD_B "movq (%[b]),%%mm2\n\tmovq 8(%[b]),%%mm3\n\t"
#define XRGB_LOAD_ONE "movd %[one],%%mm2\n\tpunpckldq %%mm2,%%mm2\n\tmovq %%mm2,%%mm3\n\t"
#define XRGB_MASK "movd %[mask],%%mm4\n\tpunpckldq %%mm4,%%mm4\n\tpand %%mm4,%%mm2\n\tpand %%mm4,%%mm3\n\t"
#define XRGB_ADD "paddusb %%mm2,%%mm0\n\tpaddusb %%mm3,%%mm1\n\t"
#define XRGB_SCALE_PAIR(a,b) \
    "movq %%" a ",%%mm5\n\tmovq %%" b ",%%mm6\n\t" \
    "punpcklbw %%mm4,%%" a "\n\tpunpckhbw %%mm4,%%mm5\n\t" \
    "punpcklbw %%mm4,%%" b "\n\tpunpckhbw %%mm4,%%mm6\n\t" \
    "pmullw %%" b ",%%" a "\n\tpmullw %%mm6,%%mm5\n\t" \
    "psrlw $8,%%" a "\n\tpsrlw $8,%%mm5\n\tpackuswb %%mm5,%%" a "\n\t"
#define XRGB_SCALE "pxor %%mm4,%%mm4\n\t" XRGB_SCALE_PAIR("mm0","mm2") XRGB_SCALE_PAIR("mm1","mm3")
#define XRGB_STORE "movq %%mm0,(%[d])\n\tmovq %%mm1,8(%[d])\n\temms"
#define XRGB_MIX(LOAD_B,OP) \
    __asm__ volatile(XRGB_LOAD_A LOAD_B XRGB_MASK OP XRGB_STORE : : \
                     [d]"r"(d),[a]"r"(a),[b]"r"(b),[one]"rm"(one),[mask]"rm"(mask) : \
                     "memory","mm0","mm1","mm2","mm3","mm4","mm5","mm6", \
                     "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)")
template<bool scale> static inline void mix_colors_mmx4(unsigned long *d, const unsigned long *a,
                                                        const unsigned long *b, int one, int mask)
{
    if(scale) {
        if(b) { XRGB_MIX(XRGB_LOAD_B,XRGB_SCALE); }
        else  { XRGB_MIX(XRGB_LOAD_ONE,XRGB_SCALE); }
    } else {
        if(b) { XRGB_MIX(XRGB_LOAD_B,XRGB_ADD); }
        else  { XRGB_MIX(XRGB_LOAD_ONE,XRGB_ADD); }
    }
}
#undef XRGB_MIX
#undef XRGB_STORE
#undef XRGB_SCALE
#undef XRGB_SCALE_PAIR
#undef XRGB_ADD
#undef XRGB_MASK
#undef XRGB_LOAD_ONE
#undef XRGB_LOAD_B
#undef XRGB_LOAD_A
#endif
template<bool scale> static inline void mix_colors(unsigned long *d, const unsigned long *a, const unsigned long *b, int one, int mask, unsigned int n)
{
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_RGB_STREAM_MMX) && DUKEMP_XBOX_RGB_STREAM_MMX
    for(;n>=4;n-=4,d+=4,a+=4) {
        mix_colors_mmx4<scale>(d,a,b,one,mask);
        if(b)b+=4;
    }
    // Preserve the original short group's input snapshot, without overreading
    // one, two or three colors (including partial overlap of valid arrays).
    unsigned long x[3],y[3];
    for(unsigned i=0;i<n;++i) {
        x[i]=a[i];
        y[i]=(b?b[i]:(unsigned long)one)&(unsigned long)mask;
    }
    for(unsigned i=0;i<n;++i)
        d[i]=scale?rgb_scale(x[i],y[i]):rgb_add(x[i],y[i]);
#else
	int4 with = { one, one, one, one }, keep = { mask, mask, mask, mask };  // with: b is 0, the same color for all

	while (n) {
		unsigned int count = n < 4 ? n : 4;
		int4 x = { 0, 0, 0, 0 }, y = with;
		if (count == 4) {
			memcpy(&x, a, sizeof(x));
			if (b)
				memcpy(&y, b, sizeof(y));
		} else
			for (unsigned int i = 0; i < count; i++) {
				x[i] = a[i];
				if (b)
					y[i] = b[i];
			}
		y &= keep;
		x = (int4)(scale ? scale_colors((byte16)x, (byte16)y) : add_colors((byte16)x, (byte16)y));
		if (count == 4)
			memcpy(d, &x, sizeof(x));
		else
			for (unsigned int i = 0; i < count; i++)
				d[i] = x[i];
		n -= count;
		d += count;
		a += count;
		if (b)
			b += count;
	}
#endif
}

void __fastcall default_rgb_stream_add(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
{
	mix_colors<false>(d, a, b, 0, -1, n);
}

// unit: src/p3shared/rgb_stream.cpp
// replaces: void __fastcall default_rgb_stream_add_noalpha(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
void __fastcall default_rgb_stream_add_noalpha(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
{
	mix_colors<false>(d, a, b, 0, 0xffffff, n);
}

// unit: src/p3shared/rgb_stream.cpp
// replaces: void __fastcall default_rgb_stream_scale(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
void __fastcall default_rgb_stream_scale(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
{
	mix_colors<true>(d, a, b, 0, -1, n);
}

// unit: src/p3shared/rgb_stream.cpp
// replaces: void __fastcall default_rgb_stream_scale_const(unsigned long *d, const unsigned long *a, unsigned long scale, unsigned int n)
void __fastcall default_rgb_stream_scale_const(unsigned long *d, const unsigned long *a, unsigned long scale, unsigned int n)
{
	mix_colors<true>(d, a, 0, scale, -1, n);
}
