// unit: src/p3shared/vmath.cpp
// replaces: void sincos(double angle, double *s, double *c)
// Port: the instruction FSINCOS. prelude.h gives the function another name.
void sincos(double angle, double *s, double *c)
{
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_PAIRED_SINCOS) && DUKEMP_XBOX_PAIRED_SINCOS
    // Binary64 signed zero or bounded ordinary normal angle only.
    // Keep the existing separate functions for every other input.
    typedef char xbox_binary64[sizeof(angle)==sizeof(uint64_t)?1:-1];
    (void)sizeof(xbox_binary64);
    uint64_t raw;
    __builtin_memcpy(&raw,&angle,sizeof(raw));
    const uint64_t mag=raw&0x7fffffffffffffffULL;
    if(!mag||(mag>=0x0010000000000000ULL&&mag<=0x401921fb54442d18ULL)){
        __asm__ volatile("fldl %2\n\tfsincos\n\tfstpl %0\n\tfstpl %1"
                         : "=m"(*c),"=m"(*s) : "m"(angle) : "st","st(1)");
        return;
    }
#endif
	*s = sin(angle);
	*c = cos(angle);
}
