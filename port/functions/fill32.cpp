// unit: src/p3shared/vstring.cpp
// replaces: void v_memset32(void *d, int value, int n)
// Xbox ordinary 32-bit color/data fill: exact whole groups of16 words,
// no input or destination read and exact scalar tail.
void v_memset32(void *d, int value, int n)
{
    int *p=(int *)d;
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_FILL32_SSE1) && DUKEMP_XBOX_FILL32_SSE1
    if(n>=16) {
        int blocks=n/16;
        n%=16;
        __asm__ volatile(
            "movss %[bits],%%xmm0\n\t"
            "shufps $0,%%xmm0,%%xmm0\n\t"
            "1:\n\t"
            "movups %%xmm0,0(%[dst])\n\t"
            "movups %%xmm0,16(%[dst])\n\t"
            "movups %%xmm0,32(%[dst])\n\t"
            "movups %%xmm0,48(%[dst])\n\t"
            "add $64,%[dst]\n\t"
            "decl %[blocks]\n\t"
            "jnz 1b"
            : [dst] "+r"(p),[blocks] "+r"(blocks)
            : [bits] "m"(value)
            : "memory","cc","xmm0");
    }
#endif
    while(n--)
        *p++=value;
}