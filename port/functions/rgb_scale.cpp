// unit: src/p3shared/rgb.cpp
// replaces: unsigned long rgb_scale(unsigned long a, unsigned long b)
// PMULLW of the bytes, upper half of every product.
unsigned long rgb_scale(unsigned long a, unsigned long b)
{
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_PACKED_RGB_MMX) && DUKEMP_XBOX_PACKED_RGB_MMX
    if(!a||!b)return 0;
    unsigned long r;
    __asm__ volatile("movd %1,%%mm0\n\tmovd %2,%%mm1\n\t"
                     "pxor %%mm2,%%mm2\n\tpunpcklbw %%mm2,%%mm0\n\tpunpcklbw %%mm2,%%mm1\n\t"
                     "pmullw %%mm1,%%mm0\n\tpsrlw $8,%%mm0\n\tpackuswb %%mm0,%%mm0\n\t"
                     "movd %%mm0,%0\n\temms"
                     : "=r"(r) : "r"(a),"r"(b)
                     : "mm0","mm1","mm2","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return r;
#else
	unsigned long r = 0;
	for (int i = 0; i < 32; i += 8)
		r |= ((((a >> i) & 0xff) * ((b >> i) & 0xff)) >> 8) << i;
	return r;
#endif
}
