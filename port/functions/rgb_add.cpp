// unit: src/p3shared/rgb.cpp
// replaces: unsigned long rgb_add(unsigned long a, unsigned long b)
// PADDUSB: every byte is added and stops at 255.
unsigned long rgb_add(unsigned long a, unsigned long b)
{
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_PACKED_RGB_MMX) && DUKEMP_XBOX_PACKED_RGB_MMX
    if(!b)return a;
    unsigned long r;
    __asm__ volatile("movd %1,%%mm0\n\tmovd %2,%%mm1\n\tpaddusb %%mm1,%%mm0\n\t"
                     "movd %%mm0,%0\n\temms"
                     : "=r"(r) : "r"(a),"r"(b)
                     : "mm0","mm1","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return r;
#else
#if defined(__arm__) && defined(__ARM_FEATURE_SIMD32)
	return __builtin_arm_uqadd8(a, b);  // the same instruction
#endif
	unsigned long r = 0;
	for (int i = 0; i < 32; i += 8) {
		unsigned long n = ((a >> i) & 0xff) + ((b >> i) & 0xff);
		r |= (n > 0xff ? 0xff : n) << i;
	}
	return r;
#endif
}
