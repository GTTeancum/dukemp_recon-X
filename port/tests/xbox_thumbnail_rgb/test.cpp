#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <vector>
#include "xbox_thumbnail_rgb.h"

struct read_context {
    unsigned width,height,reads,limit,last;
    bool monotonic;
    const unsigned char *image;
};
static bool pull(void *v,unsigned y,unsigned char *row,size_t bytes){
    read_context&c=*(read_context*)v;
    if(y>=c.height||bytes!=(size_t)c.width*3)return false;
    if(c.reads&&y<=c.last)c.monotonic=false;
    if(c.reads==c.limit)return false;
    c.last=y;++c.reads;
    memcpy(row,c.image+(size_t)y*bytes,bytes);
    return true;
}
static unsigned cases,bytes_checked,guards,rows_checked;
static unsigned char pixel(unsigned x,unsigned y,unsigned c){
    return (unsigned char)(23*x+41*y+53*c+(x^y)*7+(x*y)%29);
}
static void one(unsigned sw,unsigned sh,unsigned dw,unsigned dh){
    const size_t in=(size_t)sw*sh*3, rb=(size_t)sw*3, ob=(size_t)dw*dh*3;
    std::vector<unsigned char> src(in),row(rb+32,0xa4),out(ob+32,0x5b);
    for(unsigned y=0;y<sh;++y)for(unsigned x=0;x<sw;++x)for(unsigned c=0;c<3;++c)
        src[((size_t)y*sw+x)*3+c]=pixel(x,y,c);
    read_context ctx{sw,sh,0,~0u,0,true,src.data()};
    assert(port_xbox_thumbnail_rgb(sw,sh,dw,dh,row.data()+16,rb,out.data()+16,ob,pull,&ctx));
    unsigned expected_rows=0,prev=~0u;
    const uint64_t dx=(uint64_t(sw)*65536)/dw,dy=(uint64_t(sh)*65536)/dh;
    for(unsigned y=0;y<dh;++y){
        unsigned sy=(unsigned)((uint64_t(y)*dy)/65536u);
        if(sy!=prev){++expected_rows;prev=sy;}
        for(unsigned x=0;x<dw;++x){
            unsigned sx=(unsigned)((uint64_t(x)*dx)/65536u);
            for(unsigned c=0;c<3;++c){
                assert(out[16+((size_t)y*dw+x)*3+c]==pixel(sx,sy,c));
                ++bytes_checked;
            }
        }
    }
    assert(ctx.reads==expected_rows&&ctx.monotonic&&ctx.last==prev);
    rows_checked+=ctx.reads;
    for(unsigned i=0;i<16;++i){
        assert(row[i]==0xa4&&row[rb+16+i]==0xa4);
        assert(out[i]==0x5b&&out[ob+16+i]==0x5b);
        guards+=4;
    }
    ++cases;
}
int main(){
    one(640,480,128,64); one(640,480,640,480);
    one(1280,720,128,64);
    one(12,17,5,7); one(4,1,19,9); one(20,4,1,15);
    one(20,4,20,4); one(8,13,31,1); one(2048,17,63,33);
    unsigned char source[4*4*3]={},row[12],out[48];
    read_context ctx{4,4,0,4,0,true,source};
    const auto fail=[&](unsigned sw,unsigned sh,unsigned dw,unsigned dh,unsigned char *r,size_t rn,unsigned char *o,size_t on,port_xbox_thumbnail_row fn){
        memset(out,0x71,sizeof(out));ctx.reads=0;
        assert(!port_xbox_thumbnail_rgb(sw,sh,dw,dh,r,rn,o,on,fn,&ctx));
        assert(ctx.reads==0);
        for(unsigned char x:out)assert(x==0x71);
        ++guards;
    };
    fail(0,4,4,4,row,12,out,48,pull); fail(4,0,4,4,row,12,out,48,pull);
    fail(4,4,0,4,row,12,out,48,pull); fail(4,4,4,0,row,12,out,48,pull);
    fail(3,4,4,4,row,12,out,48,pull); fail(2052,4,4,4,row,12,out,48,pull);
    fail(4,2049,4,4,row,12,out,48,pull); fail(4,4,2049,4,row,12,out,48,pull);
    fail(4,4,4,2049,row,12,out,48,pull); fail(4,4,4,4,0,12,out,48,pull);
    fail(4,4,4,4,row,11,out,48,pull); fail(4,4,4,4,row,12,0,48,pull);
    fail(4,4,4,4,row,12,out,47,pull); fail(4,4,4,4,row,12,out,48,0);
    fail(4,4,4,4,out,12,out,48,pull);
    fail(4,4,4,4,out+36,12,out,48,pull);
    memset(out,0xa5,sizeof(out));ctx.reads=0;ctx.limit=2;
    assert(!port_xbox_thumbnail_rgb(4,4,4,4,row,12,out,48,pull,&ctx));
    assert(ctx.reads==2);
    for(unsigned i=0;i<24;++i)assert(out[i]==0);
    for(unsigned i=24;i<48;++i)assert(out[i]==0xa5);
    ++guards;
    printf("PASS %u RGB cases, %u exact bytes, %u source rows, %u bound/guard checks\n",cases,bytes_checked,rows_checked,guards);
}
