// unit: src/p3shared/rgb_stream.cpp
// replaces: void __fastcall default_rgb_stream_add(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
// Port: four colors at a time, as the original does with MMX (rgb_stream_add_mmx).
#include <string.h>
#include "vectors.h"
template<bool scale> static inline void mix_colors(unsigned long *d, const unsigned long *a, const unsigned long *b, int one, int mask, unsigned int n)
{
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
