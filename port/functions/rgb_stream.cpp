// unit: src/p3shared/rgb_stream.cpp
// replaces: void __fastcall default_rgb_stream_add(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
// Port: the sum of two lamps on each vertex. The original has it in MMX (rgb_stream_add_mmx); a call of rgb_add for each vertex cost as much as the lamps.
#include "neon_light.h"
void __fastcall default_rgb_stream_add(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
{
	unsigned int done = neon_add_colors(d, a, b, n);
	for (d += done, a += done, b += done, n -= done; n; n--)
		*d++ = rgb_add(*a++, *b++);
}

// unit: src/p3shared/rgb_stream.cpp
// replaces: void __fastcall default_rgb_stream_scale(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
void __fastcall default_rgb_stream_scale(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
{
	unsigned int done = neon_scale_colors(d, a, b, n);
	for (d += done, a += done, b += done, n -= done; n; n--)
		*d++ = rgb_scale(*a++, *b++);
}
