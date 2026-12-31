// unit: src/p3shared/rgb.cpp
// replaces: unsigned long rgb_sub(unsigned long a, unsigned long b)
// PSUBUSB: every byte is subtracted and stops at 0.
unsigned long rgb_sub(unsigned long a, unsigned long b)
{
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_PACKED_RGB_MMX) && DUKEMP_XBOX_PACKED_RGB_MMX
    if(!b)return a;
    unsigned long r;
    __asm__ volatile("movd %1,%%mm0\n\tmovd %2,%%mm1\n\tpsubusb %%mm1,%%mm0\n\t"
                     "movd %%mm0,%0\n\temms"
                     : "=r"(r) : "r"(a),"r"(b)
                     : "mm0","mm1","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return r;
#else
	unsigned long r = 0;
	for (int i = 0; i < 32; i += 8) {
		unsigned long x = (a >> i) & 0xff, y = (b >> i) & 0xff;
		r |= (x > y ? x - y : 0) << i;
	}
	return r;
#endif
}
