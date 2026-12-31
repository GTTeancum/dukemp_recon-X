#include "xbox_dxt_codec.h"
#include <string.h>
#define STB_DXT_IMPLEMENTATION
#define STB_DXT_STATIC
#include "stb_dxt.h"
unsigned port_xbox_dxt_block_bytes(port_xbox_dxt_mode mode){
    return mode==PORT_XBOX_DXT1?8u:mode==PORT_XBOX_DXT3||mode==PORT_XBOX_DXT5?16u:0u;
}
bool port_xbox_dxt_extent(unsigned w,unsigned h,port_xbox_dxt_mode mode,unsigned &bx,unsigned &by,size_t &bytes){
    const unsigned block=port_xbox_dxt_block_bytes(mode);
    if(!block||!w||!h||w>4096u||h>4096u)return false;
    unsigned x=(w+3u)/4u,y=(h+3u)/4u;size_t n=(size_t)x*y*block;
    bx=x;by=y;bytes=n;return true;
}
bool port_xbox_dxt_chain_budget(unsigned w,unsigned h,unsigned levels,port_xbox_dxt_mode mode,size_t&direct,size_t&compressed){
    if(!levels||levels>12u||!w||!h||w>2048u||h>2048u||(w&(w-1u))||(h&(h-1u)))return false;
    unsigned possible=1,largest=w>h?w:h;while(largest>1u){largest>>=1;++possible;}
    if(levels!=1u&&levels!=possible)return false;
    size_t d=0,c=0;for(unsigned i=0;i<levels;++i){unsigned bx,by;size_t cb;if(!port_xbox_dxt_extent(w,h,mode,bx,by,cb))return false;d+=(size_t)w*h*4u;c+=cb;w=w>1u?w/2u:1u;h=h>1u?h/2u:1u;}
    direct=d;compressed=c;return (c+4095u)/4096u<(d+4095u)/4096u;
}
static void encode_rgba(unsigned char block[64],port_xbox_dxt_mode mode,unsigned char*out){
    if(mode==PORT_XBOX_DXT3){
        // The DXT3 explicit-alpha half precedes the ordinary opaque BC1
        // color block. Preserve the standard four-bit alpha expansion.
        for(unsigned i=0;i<8;++i){unsigned a=(block[8u*i+3u]+8u)/17u,b=(block[8u*i+7u]+8u)/17u;out[i]=(unsigned char)(a|(b<<4));}
        for(unsigned i=0;i<16;++i)block[i*4u+3u]=255u;
        stb_compress_dxt_block(out+8,block,0,STB_DXT_HIGHQUAL);
    }else{
        if(mode==PORT_XBOX_DXT1)for(unsigned i=0;i<16;++i)block[i*4u+3u]=255u;
        stb_compress_dxt_block(out,block,mode==PORT_XBOX_DXT5?1:0,STB_DXT_HIGHQUAL);
    }
}
bool port_xbox_dxt_encode_block(const port_xbox_dxt_input &p,const unsigned char *pixels,
    unsigned w,unsigned h,unsigned bx,unsigned by,port_xbox_dxt_mode mode,unsigned char *out){
    unsigned nx,ny;size_t bytes;
    if(!pixels||!out||(p.components!=3&&p.components!=4)||!port_xbox_dxt_extent(w,h,mode,nx,ny,bytes)||bx>=nx||by>=ny)return false;
    // BC1 is reserved for opaque source textures. Never silently discard a
    // source alpha channel (even if the individual block happens opaque).
    if(mode==PORT_XBOX_DXT1&&!p.opaque&&p.components==4)return false;
    unsigned char block[64];
    for(unsigned y=0;y<4;++y)for(unsigned x=0;x<4;++x){
        unsigned row=by*4u+y,col=bx*4u+x;if(row>=h)row=h-1;if(col>=w)col=w-1;
        const unsigned char *s=pixels+((size_t)row*w+col)*p.components;unsigned char *d=block+4u*(4u*y+x);
        d[0]=s[p.bgr?2u:0u];d[1]=s[1];d[2]=s[p.bgr?0u:2u];
        unsigned a=p.opaque||p.components==3?255u:s[3];d[3]=(unsigned char)(p.binary_alpha?(a>=128u?255u:0u):a);
    }
    encode_rgba(block,mode,out);
    return true;
}

static unsigned le16(const unsigned char*p){return unsigned(p[0])|(unsigned(p[1])<<8);}
static void decode565(unsigned c,unsigned char *o){unsigned r=(c>>11)&31,g=(c>>5)&63,b=c&31;o[0]=(unsigned char)((r<<3)|(r>>2));o[1]=(unsigned char)((g<<2)|(g>>4));o[2]=(unsigned char)((b<<3)|(b>>2));o[3]=255;}
static void decode_old(const unsigned char*p,port_xbox_dxt_mode mode,unsigned char*out){
    const unsigned char*c=p+(mode==PORT_XBOX_DXT1?0:8);unsigned c0=le16(c),c1=le16(c+2);unsigned char pal[4][4];decode565(c0,pal[0]);decode565(c1,pal[1]);
    if(c0>c1||mode!=PORT_XBOX_DXT1){for(unsigned j=0;j<3;++j){pal[2][j]=(unsigned char)((2u*pal[0][j]+pal[1][j])/3u);pal[3][j]=(unsigned char)((pal[0][j]+2u*pal[1][j])/3u);}pal[2][3]=pal[3][3]=255;}
    else{for(unsigned j=0;j<3;++j)pal[2][j]=(unsigned char)((pal[0][j]+pal[1][j])/2u);pal[2][3]=255;memset(pal[3],0,4);pal[3][3]=255;}
    for(unsigned i=0;i<16;++i)memcpy(out+i*4u,pal[(c[4+i/4]>>(2u*(i%4)))&3u],4);
    if(mode==PORT_XBOX_DXT3)for(unsigned i=0;i<16;++i)out[4*i+3]=(unsigned char)(((p[i/2]>>(4u*(i&1u)))&15u)*17u);
    if(mode==PORT_XBOX_DXT5){unsigned a[8]={p[0],p[1]};if(a[0]>a[1])for(unsigned i=1;i<=6;++i)a[i+1]=((7u-i)*a[0]+i*a[1])/7u;else{for(unsigned i=1;i<=4;++i)a[i+1]=((5u-i)*a[0]+i*a[1])/5u;a[6]=0;a[7]=255;}
        uint64_t bits=0;for(unsigned i=0;i<6;++i)bits|=uint64_t(p[2+i])<<(8u*i);for(unsigned i=0;i<16;++i)out[4*i+3]=(unsigned char)a[(bits>>(3u*i))&7u];}
}
bool port_xbox_dxt_patch_block(const port_xbox_dxt_input&p,const unsigned char *pixels,
    unsigned tw,unsigned th,unsigned x,unsigned y,unsigned w,unsigned h,unsigned bx,unsigned by,
    port_xbox_dxt_mode mode,const unsigned char*old,unsigned char*out){
    unsigned nx,ny;size_t bytes;if(!pixels||!old||!out||(p.components!=3&&p.components!=4)||!port_xbox_dxt_extent(tw,th,mode,nx,ny,bytes)||!w||!h||x>tw||y>th||w>tw-x||h>th-y||bx>=nx||by>=ny||bx<x/4u||by<y/4u||bx>=(x+w+3u)/4u||by>=(y+h+3u)/4u)return false;
    if(mode==PORT_XBOX_DXT1&&!p.opaque&&p.components==4)return false;
    unsigned char block[64];decode_old(old,mode,block);
    for(unsigned j=0;j<4;++j)for(unsigned i=0;i<4;++i){unsigned rx=4u*bx+i,ry=4u*by+j;if(rx>=tw)rx=tw-1;if(ry>=th)ry=th-1;if(rx<x||ry<y||rx>=x+w||ry>=y+h)continue;
        const unsigned char*s=pixels+((size_t)(ry-y)*w+(rx-x))*p.components;unsigned char*d=block+(j*4u+i)*4u;d[0]=s[p.bgr?2u:0u];d[1]=s[1];d[2]=s[p.bgr?0u:2u];unsigned a=p.opaque||p.components==3?255u:s[3];d[3]=(unsigned char)(p.binary_alpha?(a>=128u?255u:0u):a);}
    encode_rgba(block,mode,out);return true;
}
