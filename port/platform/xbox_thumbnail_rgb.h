#ifndef PORT_XBOX_THUMBNAIL_RGB_H
#define PORT_XBOX_THUMBNAIL_RGB_H
#include <stddef.h>
#include <stdint.h>

/* RGB888, tightly packed, top-origin source rows. No heap or image owner.
 * The caller owns disjoint row/output storage; a false read never publishes
 * a completed thumbnail. The sample coordinates are the original 16.16
 * nearest-texel accumulation, not an affine floating-point approximation. */
typedef bool (*port_xbox_thumbnail_row)(void *, unsigned, unsigned char *, size_t);
static inline bool port_xbox_thumbnail_rgb(unsigned sw,unsigned sh,unsigned dw,unsigned dh,
    unsigned char *row,size_t row_bytes,unsigned char *out,size_t out_bytes,
    port_xbox_thumbnail_row read,void *context)
{
    if(!sw||!sh||!dw||!dh||sw>2048||sh>2048||dw>2048||dh>2048||
       (sw&3)||!row||!out||!read)return false;
    const size_t rb=(size_t)sw*3,ob=(size_t)dw*dh*3;
    if(row_bytes<rb||out_bytes<ob)return false;
    const uintptr_t r=(uintptr_t)row,o=(uintptr_t)out;
    if(r>UINTPTR_MAX-rb||o>UINTPTR_MAX-ob||
       (r<o+ob&&o<r+rb))return false;
    const uint32_t dx=((uint32_t)sw<<16)/dw,dy=((uint32_t)sh<<16)/dh;
    uint32_t fy=0;
    unsigned last=~0u;
    for(unsigned y=0;y<dh;++y,fy+=dy){
        const unsigned sy=fy>>16;
        if(sy>=sh)return false;
        if(sy!=last){
            if(!read(context,sy,row,rb))return false;
            last=sy;
        }
        uint32_t fx=0;
        for(unsigned x=0;x<dw;++x,fx+=dx){
            const unsigned sx=fx>>16;
            if(sx>=sw)return false;
            const unsigned char *p=row+(size_t)sx*3;
            *out++=p[0];*out++=p[1];*out++=p[2];
        }
    }
    return true;
}
#endif
