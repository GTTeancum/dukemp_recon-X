// unit: src/p3shared/rgb.cpp
// replaces: unsigned long rgb_add(unsigned long a, unsigned long b)
// PADDUSB: every byte is added and stops at 255.
unsigned long rgb_add(unsigned long a, unsigned long b)
{
#if defined(__arm__) && defined(__ARM_FEATURE_SIMD32)
	return __builtin_arm_uqadd8(a, b);  // the same instruction
#endif
	unsigned long r = 0;
	for (int i = 0; i < 32; i += 8) {
		unsigned long n = ((a >> i) & 0xff) + ((b >> i) & 0xff);
		r |= (n > 0xff ? 0xff : n) << i;
	}
	return r;
}
