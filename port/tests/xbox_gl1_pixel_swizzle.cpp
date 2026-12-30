#include "xbox_gl1_pixel_math.h"
extern "C" {
#include "swizzle.h"
}
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(q) do{if(!(q)){std::fprintf(stderr,"FAIL line %d\n",__LINE__);std::abort();}}while(0)
using B=std::vector<unsigned char>;
static unsigned cases=0,spans=0,guards=0;
static unsigned char byte(unsigned long i){return (unsigned char)(i*73u+(i>>3)*19u+17u);}
static void oracle(const port_xbox_gl1_pixel_layout&p,unsigned char*d,const unsigned char*s,size_t n){
 for(size_t i=0;i<n;++i,s+=p.components){unsigned r=s[p.bgr?2:0],g=s[1],b=s[p.bgr?0:2],a=p.components==4?s[3]:255;
  if(p.deep){*d++=r;*d++=g;*d++=b;*d++=p.opaque?255:a;}
  else {unsigned z=p.rgba4?4096*(a/16)+256*(r/16)+16*(g/16)+b/16:32768*(p.rgb5?1:a/128)+1024*(r/8)+32*(g/8)+b/8; *d++=(unsigned char)(z%256);*d++=(unsigned char)(z/256);}
 }
}
static void guard(const B&b,unsigned char v){for(unsigned i=0;i<8;++i){CHECK(b[i]==v);CHECK(b[b.size()-1-i]==v);}++guards;}
static void run(unsigned dw,unsigned dh,unsigned x,unsigned y,unsigned w,unsigned h,const port_xbox_gl1_pixel_layout&p,unsigned cap){
 unsigned bpp=p.deep?4:2;size_t n=(size_t)w*h,dn=(size_t)dw*dh*bpp;
 B source(n*p.components+16,0xD7),linear(n*bpp+16,0x8D),packed(n*bpp+16,0x9E),base(dn),expected,full(dn+16,0xB1),chunk(dn+16,0xC2),readback(dn+16,0xE3),scratch(cap+16,0xF4);
 for(size_t i=0;i<n*p.components;++i)source[8+i]=byte(i); if(p.components==4){const unsigned char al[]={0,1,127,128,254,255};for(size_t i=0;i<n;++i)source[8+i*4+3]=al[i%6];}
 const B saved=source;oracle(p,linear.data()+8,source.data()+8,n);port_xbox_gl1_convert_pixels(p,packed.data()+8,source.data()+8,n);CHECK(!memcmp(linear.data()+8,packed.data()+8,n*bpp));
 for(size_t i=0;i<dn;++i)base[i]=byte(i+333);expected=base;swizzle_rect(base.data(),dw,dh,full.data()+8,dw*bpp,bpp);swizzle_rect(base.data(),dw,dh,chunk.data()+8,dw*bpp,bpp);
 if(x==0&&y==0&&w==dw&&h==dh)swizzle_rect(linear.data()+8,w,h,full.data()+8,w*bpp,bpp);else swizzle_subrect(linear.data()+8,x,y,w,h,full.data()+8,dw,dh,bpp);
 for(unsigned r=0;r<h;++r)memcpy(expected.data()+((size_t)(y+r)*dw+x)*bpp,linear.data()+8+(size_t)r*w*bpp,(size_t)w*bpp);
 unsigned row=0,col=0;size_t done=0;port_xbox_gl1_chunk_span s;
 while(port_xbox_gl1_next_chunk(w,h,bpp,cap,row,col,s)){
  CHECK(s.source_pixel==done&&s.count==(size_t)s.w*s.h&&s.count&&s.count*bpp<=cap&&s.x+s.w<=w&&s.y+s.h<=h);CHECK(s.source_pixel==(size_t)s.y*w+s.x);CHECK(s.h==1||(s.x==0&&s.w==w));CHECK(done+s.count<=n);
  std::fill(scratch.begin(),scratch.end(),0xF4);port_xbox_gl1_convert_pixels(p,scratch.data()+8,source.data()+8+s.source_pixel*p.components,s.count);CHECK(!memcmp(scratch.data()+8,linear.data()+8+s.source_pixel*bpp,s.count*bpp));for(size_t i=s.count*bpp;i<cap;++i)CHECK(scratch[8+i]==0xF4);guard(scratch,0xF4);
  swizzle_subrect(scratch.data()+8,x+s.x,y+s.y,s.w,s.h,chunk.data()+8,dw,dh,bpp);done+=s.count;++spans;
 }
 CHECK(row==h&&col==0&&done==n);CHECK(source==saved);CHECK(!memcmp(full.data()+8,chunk.data()+8,dn));unswizzle_rect(chunk.data()+8,dw,dh,readback.data()+8,dw*bpp,bpp);CHECK(!memcmp(readback.data()+8,expected.data(),dn));
 guard(source,0xD7);guard(linear,0x8D);guard(packed,0x9E);guard(full,0xB1);guard(chunk,0xC2);guard(readback,0xE3);++cases;
}
static void reject(unsigned w,unsigned h,unsigned bpp,unsigned cap,unsigned row,unsigned col){unsigned r=row,c=col;port_xbox_gl1_chunk_span s={7,8,9,10,11,12};CHECK(!port_xbox_gl1_next_chunk(w,h,bpp,cap,r,c,s));CHECK(r==row&&c==col&&s.x==7&&s.y==8&&s.w==9&&s.h==10&&s.source_pixel==11&&s.count==12);++guards;}
int main(){
 const unsigned dims[][2]={{1,1},{1,8},{8,1},{2,2},{4,16},{16,4},{32,32},{128,64},{64,128},{256,128},{2048,1},{1,2048},{4096,1},{1,4096}};
 for(unsigned components:{3u,4u})for(bool bgr:{false,true})for(unsigned fmt=0;fmt<5;++fmt){port_xbox_gl1_pixel_layout p={components,bgr,fmt<2,fmt==2,fmt==3,fmt==0};for(auto &d:dims)for(unsigned cap:{17u,4096u})run(d[0],d[1],0,0,d[0],d[1],p,cap);for(unsigned cap:{4u,17u,4096u}){run(64,32,3,5,53,19,p,cap);run(64,32,63,31,1,1,p,cap);run(64,32,0,0,64,32,p,cap);}for(unsigned w=256,h=128;;w=std::max(1u,w/2),h=std::max(1u,h/2)){run(w,h,0,0,w,h,p,4096);if(w==1&&h==1)break;}}
 reject(0,1,4,4096,0,0);reject(1,0,4,4096,0,0);reject(4097,1,4,4096,0,0);reject(1,4097,4,4096,0,0);reject(1,1,3,4096,0,0);reject(1,1,4,3,0,0);reject(1,1,4,4097,0,0);reject(8,8,4,4096,8,0);reject(8,8,4,4096,0,8);reject(8,8,4,4096,0,1);reject(64,8,4,16,0,3);
 std::printf("PASS GL1 pixel/swizzle cases=%u spans=%u guards=%u\n",cases,spans,guards);
}
