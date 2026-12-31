#include "xbox_dxt_codec.h"
#include "xbox_gl1_color_cardinality.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <algorithm>
static unsigned checks;
static void ck(bool v){++checks;if(!v){printf("HOLD %u\n",checks);exit(1);}}
static unsigned u16(const unsigned char*p){return unsigned(p[0])|(unsigned(p[1])<<8);}
static void endpoint(unsigned c,unsigned char *o){unsigned r=(c>>11)&31,g=(c>>5)&63,b=c&31;o[0]=(unsigned char)((r<<3)|(r>>2));o[1]=(unsigned char)((g<<2)|(g>>4));o[2]=(unsigned char)((b<<3)|(b>>2));o[3]=255;}
// Independent decoded BC1/BC2/BC3 interpretation for the synthetic oracle.
static void decode(const unsigned char *p,port_xbox_dxt_mode mode,unsigned char*out){
    const unsigned char*c=p+(mode==PORT_XBOX_DXT1?0:8);unsigned c0=u16(c),c1=u16(c+2);unsigned char pal[4][4];endpoint(c0,pal[0]);endpoint(c1,pal[1]);
    if(c0>c1||mode!=PORT_XBOX_DXT1){for(unsigned j=0;j<3;++j){pal[2][j]=(unsigned char)((2u*pal[0][j]+pal[1][j])/3u);pal[3][j]=(unsigned char)((pal[0][j]+2u*pal[1][j])/3u);}pal[2][3]=pal[3][3]=255;}
    else{for(unsigned j=0;j<3;++j)pal[2][j]=(unsigned char)((pal[0][j]+pal[1][j])/2u);pal[2][3]=255;memset(pal[3],0,4);}
    for(unsigned i=0;i<16;++i)memcpy(out+4u*i,pal[(c[4+i/4]>>(2u*(i%4)))&3u],4);
    if(mode==PORT_XBOX_DXT3)for(unsigned i=0;i<16;++i)out[4*i+3]=(unsigned char)(((p[i/2]>>(4u*(i&1u)))&15u)*17u);
    if(mode==PORT_XBOX_DXT5){unsigned a[8]={p[0],p[1]};if(a[0]>a[1])for(unsigned i=1;i<=6;++i)a[i+1]=((7u-i)*a[0]+i*a[1])/7u;else {for(unsigned i=1;i<=4;++i)a[i+1]=((5u-i)*a[0]+i*a[1])/5u;a[6]=0;a[7]=255;}
        uint64_t bits=0;for(unsigned i=0;i<6;++i)bits|=uint64_t(p[2+i])<<(8u*i);for(unsigned i=0;i<16;++i)out[4*i+3]=(unsigned char)a[(bits>>(3u*i))&7u];}
}
static unsigned err(unsigned a,unsigned b){return a>b?a-b:b-a;}
int main(){
    unsigned bx=0,by=0;size_t bytes=0;ck(port_xbox_dxt_extent(512,512,PORT_XBOX_DXT1,bx,by,bytes)&&bx==128&&by==128&&bytes==131072);ck(port_xbox_dxt_extent(512,512,PORT_XBOX_DXT5,bx,by,bytes)&&bytes==262144);ck(port_xbox_dxt_extent(1,2,PORT_XBOX_DXT3,bx,by,bytes)&&bx==1&&by==1&&bytes==16);ck(!port_xbox_dxt_extent(0,1,PORT_XBOX_DXT1,bx,by,bytes));
    size_t db=0,cb=0;ck(port_xbox_dxt_chain_budget(64,32,1,PORT_XBOX_DXT1,db,cb)&&db==8192&&cb==1024);ck(port_xbox_dxt_chain_budget(64,32,7,PORT_XBOX_DXT5,db,cb)&&db==10924&&cb==2768);ck(!port_xbox_dxt_chain_budget(2048,1,12,PORT_XBOX_DXT5,db,cb)&&db==16380&&cb>16384);ck(!port_xbox_dxt_chain_budget(1024,2,11,PORT_XBOX_DXT5,db,cb)&&db==12284&&cb==8208);
    ck(port_xbox_dxt_chain_budget(128,128,8,PORT_XBOX_DXT1,db,cb)&&db==87380&&cb==10936&&cb/4096u+(cb%4096u!=0)==3u);
    ck(port_xbox_dxt_chain_budget(128,128,8,PORT_XBOX_DXT5,db,cb)&&db==87380&&cb==21872&&cb/4096u+(cb%4096u!=0)==6u);
    ck(port_xbox_dxt_chain_budget(128,128,1,PORT_XBOX_DXT1,db,cb)&&db==65536&&cb==8192&&cb/4096u+(cb%4096u!=0)==2u);
    unsigned char src[64],bgra[64],encoded[16],same[16],out[64];uint64_t rgb_sq=0,alpha_sq=0;unsigned rgb_total=0,alpha_total=0,max_a=0,max_rgb=0;
    for(unsigned seed=0;seed<256;++seed){
        for(unsigned i=0;i<16;++i){unsigned x=i%4,y=i/4;unsigned char *p=src+4*i;p[0]=(unsigned char)(16+(seed%8)*20+x*12+y*7);p[1]=(unsigned char)(12+(seed%7)*18+x*11+y*6);p[2]=(unsigned char)(22+(seed%6)*22+x*13+y*8);p[3]=(unsigned char)((x+4*y)*17);bgra[4*i]=p[2];bgra[4*i+1]=p[1];bgra[4*i+2]=p[0];bgra[4*i+3]=p[3];}
        for(auto mode:{PORT_XBOX_DXT1,PORT_XBOX_DXT3,PORT_XBOX_DXT5}){
            bool opaque=mode==PORT_XBOX_DXT1;
            ck(port_xbox_dxt_encode_block({4,false,opaque,false},src,4,4,0,0,mode,encoded));ck(port_xbox_dxt_encode_block({4,true,opaque,false},bgra,4,4,0,0,mode,same));ck(!memcmp(encoded,same,port_xbox_dxt_block_bytes(mode)));
            decode(encoded,mode,out);for(unsigned i=0;i<16;++i){for(unsigned j=0;j<3;++j){unsigned e=err(src[4*i+j],out[4*i+j]);max_rgb=std::max(max_rgb,e);rgb_sq+=e*e;++rgb_total;}unsigned e=err(opaque?255:src[4*i+3],out[4*i+3]);alpha_sq+=e*e;++alpha_total;max_a=std::max(max_a,e);if(opaque)ck(e==0);}
        }
    }
    ck(rgb_sq<rgb_total*100ull&&max_rgb<=40&&alpha_sq<alpha_total*36ull&&max_a<=24);
    for(unsigned i=0;i<16;++i){src[4*i]=255;src[4*i+1]=0;src[4*i+2]=0;src[4*i+3]=(i&1)?64:192;}
    ck(port_xbox_dxt_encode_block({4,false,false,true},src,4,4,0,0,PORT_XBOX_DXT5,encoded));decode(encoded,PORT_XBOX_DXT5,out);for(unsigned i=0;i<16;++i)ck(out[4*i+3]==((i&1)?0:255));
    ck(!port_xbox_dxt_encode_block({4,false,false,false},src,4,4,0,0,PORT_XBOX_DXT1,encoded));ck(!port_xbox_dxt_encode_block({4,false,true,false},src,4,4,1,0,PORT_XBOX_DXT1,encoded));
    const unsigned char small[6]={255,0,0,255,0,0};ck(port_xbox_dxt_encode_block({3,false,true,false},small,1,2,0,0,PORT_XBOX_DXT1,encoded));decode(encoded,PORT_XBOX_DXT1,out);for(unsigned i=0;i<16;++i)ck(out[i*4]==255&&out[i*4+1]==0&&out[i*4+2]==0&&out[i*4+3]==255);
    unsigned char red[64],patch[4]={0,255,0,255};for(unsigned i=0;i<16;++i){red[i*4]=255;red[i*4+1]=red[i*4+2]=0;red[i*4+3]=255;}
    ck(port_xbox_dxt_encode_block({4,false,true,false},red,4,4,0,0,PORT_XBOX_DXT1,encoded));
    ck(port_xbox_dxt_patch_block({4,false,true,false},patch,4,4,2,1,1,1,0,0,PORT_XBOX_DXT1,encoded,same));decode(same,PORT_XBOX_DXT1,out);
    for(unsigned i=0;i<16;++i)ck(out[4*i]==(i==6?0:255)&&out[4*i+1]==(i==6?255:0)&&out[4*i+2]==0);
    // Numeric cardinality agrees with identical canonical source conversion;
    // exact RGB8 opacity normalization does not merge meaningful RGBA alpha.
    unsigned char card[512*4];for(unsigned i=0;i<512;++i){card[4*i]=(unsigned char)i;card[4*i+1]=0;card[4*i+2]=42;card[4*i+3]=(unsigned char)(i/256);}
    port_xbox_gl1_cardinality c={};ck(port_xbox_gl1_count_colors({4,false,true,false,false,true},card,512,c)&&c.unique==256&&c.scanned==512);ck(port_xbox_gl1_count_colors({4,false,true,false,false,false},card,512,c)&&c.unique==257&&c.scanned==257);ck(port_xbox_gl1_indexed_min_pages(512*512,256)==65);ck(port_xbox_gl1_indexed_min_pages(512*512,257)==0);
    printf("PASS %u checks, RGB squared error %llu/%u max %u; alpha squared error %llu/%u max %u; 512-square BC1=131072B BC3=262144B\n",checks,(unsigned long long)rgb_sq,rgb_total,max_rgb,(unsigned long long)alpha_sq,alpha_total,max_a);return 0;
}
