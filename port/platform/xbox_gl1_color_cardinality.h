#ifndef DUKEMP_XBOX_GL1_COLOR_CARDINALITY_H
#define DUKEMP_XBOX_GL1_COLOR_CARDINALITY_H
#include <stddef.h>
#include <stdint.h>
#include "xbox_gl1_pixel_math.h"

struct port_xbox_gl1_cardinality {unsigned unique,scanned;};
// Only the same logical native RGBA8 bytes produced by the existing
// converter are counted; no pixel values are retained or returned.
inline bool port_xbox_gl1_count_colors(const port_xbox_gl1_pixel_layout &p,
    const unsigned char *src,unsigned n,port_xbox_gl1_cardinality &result) {
    if(!p.deep || (p.components!=3&&p.components!=4) || !src || !n || n>512u*512u)return false;
    uint32_t keys[512];uint32_t used[16]={};unsigned unique=0;
    for(unsigned i=0;i<n;++i,src+=p.components){
        uint32_t r=src[p.bgr?2u:0u],g=src[1],b=src[p.bgr?0u:2u];
        uint32_t a=p.opaque||p.components==3?255u:src[3];
        uint32_t k=r|(g<<8)|(b<<16)|(a<<24);
        uint32_t hash=k;hash^=hash>>16;hash*=0x7feb352du;hash^=hash>>15;hash*=0x846ca68bu;hash^=hash>>16;
        unsigned slot=hash&511u;
        while(used[slot/32u]&(1u<<(slot%32u))){if(keys[slot]==k)break;slot=(slot+1u)&511u;}
        if(!(used[slot/32u]&(1u<<(slot%32u)))){
            used[slot/32u]|=1u<<(slot%32u);keys[slot]=k;
            if(++unique==257u){result={257u,i+1u};return true;}
        }
    }
    result={unique,n};return true;
}
inline unsigned port_xbox_gl1_indexed_min_pages(unsigned pixels,unsigned unique) {
    if(!pixels||pixels>512u*512u||!unique||unique>256u)return 0;
    unsigned palette=32u;while(palette<unique)palette*=2u;
    unsigned bytes=((pixels+63u)&~63u)+palette*4u;
    return (bytes+4095u)/4096u;
}
#endif
