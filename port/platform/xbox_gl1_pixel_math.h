// Pure shared source pixel conversion and bounded chunk geometry.
// The adapter validates the GL format and source extent before calling.
#ifndef DUKEMP_XBOX_GL1_PIXEL_MATH_H
#define DUKEMP_XBOX_GL1_PIXEL_MATH_H
#include <stddef.h>

struct port_xbox_gl1_pixel_layout {
    unsigned components;
    bool bgr,deep,rgba4,rgb5,opaque;
};
inline void port_xbox_gl1_convert_pixels(const port_xbox_gl1_pixel_layout &p,
        unsigned char *out,const unsigned char *src,size_t n) {
    for(size_t i=0;i<n;++i,src+=p.components) {
        unsigned r=src[p.bgr?2:0],g=src[1],b=src[p.bgr?0:2];
        unsigned a=p.components==4?src[3]:255;
        if(p.deep) {
            out[i*4]=r;out[i*4+1]=g;out[i*4+2]=b;out[i*4+3]=p.opaque?255:a;
        } else {
            unsigned packed=p.rgba4?((a>>4)<<12)|((r>>4)<<8)|((g>>4)<<4)|(b>>4):
                ((p.rgb5?1:a>>7)<<15)|((r>>3)<<10)|((g>>3)<<5)|(b>>3);
            out[i*2]=(unsigned char)packed;out[i*2+1]=(unsigned char)(packed>>8);
        }
    }
}
struct port_xbox_gl1_chunk_span {
    unsigned x,y,w,h;
    size_t source_pixel,count;
};
// Cursor starts at row=col=0. A complete span is always contiguous in
// the original row-major input: either whole rows or one partial row.
// False leaves cursor and output unchanged (end or invalid contract).
inline bool port_xbox_gl1_next_chunk(unsigned w,unsigned h,unsigned bytespp,unsigned capacity,
        unsigned &row,unsigned &col,port_xbox_gl1_chunk_span &out) {
    if(!w||!h||w>4096||h>4096||(bytespp!=2&&bytespp!=4)||
       capacity<bytespp||capacity>4096||row>=h||col>=w)return false;
    unsigned max_pixels=capacity/bytespp;
    unsigned span_w,span_h;
    if(w<=max_pixels) {
        if(col)return false;
        span_w=w;span_h=max_pixels/w;
        if(span_h>h-row)span_h=h-row;
    } else {
        if(col%max_pixels)return false;
        span_w=w-col;if(span_w>max_pixels)span_w=max_pixels;
        span_h=1;
    }
    out={col,row,span_w,span_h,(size_t)row*w+col,(size_t)span_w*span_h};
    col+=span_w;
    if(col==w){col=0;row+=span_h;}
    return true;
}
#endif
