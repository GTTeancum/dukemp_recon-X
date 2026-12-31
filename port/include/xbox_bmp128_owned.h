// Exact fixed RGB128x64 payload on a caller-owned, mutable callback surface.
// The original BMP writer writes its complete BGR bottom-up payload once,
// ignores that synchronous write's return, then frees its separate temp.
// Only this known mutable owner may use the in-place equivalent. Restore
// the original bytes even on short/error return. No extra heap allocation.
#ifndef DUKEMP_XBOX_BMP128_OWNED_H
#define DUKEMP_XBOX_BMP128_OWNED_H
#include <stddef.h>
#include <stdint.h>
typedef long (*port_xbox_bmp_write_fn)(void *,const void *,unsigned);
static inline void port_xbox_bmp128_involution(unsigned char *pixels)
{
    const unsigned row=384u;
    for(unsigned y=0;y<32u;++y){
        unsigned char *a=pixels+y*row,*b=pixels+(63u-y)*row;
        for(unsigned x=0;x<128u;++x,a+=3,b+=3){
            const unsigned char red=a[0],green=a[1],blue=a[2];
            a[0]=b[2];a[1]=b[1];a[2]=b[0];
            b[0]=blue;b[1]=green;b[2]=red;
        }
    }
}
static inline bool port_xbox_bmp128_write_owned(void *file,unsigned char *pixels,size_t bytes,
                                                port_xbox_bmp_write_fn write)
{
    if(!file||!pixels||bytes!=24576u||!write||
       (uintptr_t)pixels>(uintptr_t)-1-bytes)return false;
    port_xbox_bmp128_involution(pixels);
    (void)write(file,pixels,(unsigned)bytes); // same existing single synchronous write
    port_xbox_bmp128_involution(pixels);
    return true; // retain original write_bmp success convention, not a write-integrity assertion
}
#endif
