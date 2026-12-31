#ifndef DUKEMP_XBOX_PBGL_MIP_LAYOUT_H
#define DUKEMP_XBOX_PBGL_MIP_LAYOUT_H
#include <stdint.h>
/* Canonical packed two-dimensional PBGL storage.  No GPU access or allocation.
 * Exactly one full level or all levels through 1x1.  'unit' is the
 * direct bytes/texel (1..4) or compressed bytes/4x4 block (8/16). */
typedef struct duke_mip_layout_t {
    uint32_t width,height,pitch,bytes,offset,total;
} duke_mip_layout_t;
static inline int duke_mip_layout(uint32_t w,uint32_t h,uint32_t levels,
        uint32_t level,uint32_t unit,int block,duke_mip_layout_t *out) {
    if(!out||!w||!h||w>4096u||h>4096u||(w&(w-1u))||(h&(h-1u))||
       !levels||levels>12u||level>=levels||
       (block?(unit!=8u&&unit!=16u):(unit<1u||unit>4u)))return 0;
    uint32_t largest=w>h?w:h,full=1;
    while(largest>1u){largest>>=1;++full;}
    if(levels!=1u&&levels!=full)return 0;
    duke_mip_layout_t m={0,0,0,0,0,0};
    uint32_t sum=0;
    for(uint32_t i=0;i<levels;++i) {
        const uint32_t cols=block?(w+3u)/4u:w;
        const uint32_t rows=block?(h+3u)/4u:h;
        const uint32_t pitch=cols*unit,bytes=pitch*rows;
        /* Products bounded by admitted dimensions, unit and block mode. */
        if(sum>UINT32_MAX-bytes)return 0;
        if(i==level){m.width=w;m.height=h;m.pitch=pitch;m.bytes=bytes;m.offset=sum;}
        sum+=bytes;
        w=w>1u?w/2u:1u;h=h>1u?h/2u:1u;
    }
    m.total=sum;*out=m;return 1;
}
#endif
