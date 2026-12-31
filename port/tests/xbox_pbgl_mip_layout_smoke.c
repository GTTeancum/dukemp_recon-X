#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "duke_mip_layout.h"
static unsigned cases,levels_checked,rejected;
static void reject(uint32_t w,uint32_t h,uint32_t n,uint32_t l,uint32_t u,int b){
    duke_mip_layout_t m={1,2,3,4,5,6},old=m;
    assert(!duke_mip_layout(w,h,n,l,u,b,&m));assert(!memcmp(&m,&old,sizeof m));++rejected;
}
static void one(uint32_t W,uint32_t H,uint32_t n,uint32_t unit,int block){
    uint64_t total=0;uint32_t w=W,h=H;
    for(uint32_t i=0;i<n;++i){
        /* Independent scalar oracle matches the original two owner formulas:
         * direct power-of-two texels; compressed ceil(width/4) by ceil(height/4). */
        uint64_t cols=block?((uint64_t)w+3)/4:w,rows=block?((uint64_t)h+3)/4:h;
        total+=cols*unit*rows;w=w>1?w/2:1;h=h>1?h/2:1;
    }
    uint64_t offset=0;w=W;h=H;
    for(uint32_t i=0;i<n;++i){
        duke_mip_layout_t m={};
        uint64_t cols=block?((uint64_t)w+3)/4:w,rows=block?((uint64_t)h+3)/4:h;
        uint64_t pitch=cols*unit,bytes=rows*pitch;
        assert(duke_mip_layout(W,H,n,i,unit,block,&m));
        assert(m.width==w&&m.height==h&&m.pitch==pitch&&m.bytes==bytes&&m.offset==offset&&m.total==total);
        assert(m.offset+m.bytes<=m.total);
        offset+=bytes;w=w>1?w/2:1;h=h>1?h/2:1;++levels_checked;
    }
    assert(offset==total);++cases;
}
int main(void){
    for(uint32_t W=1;W<=4096;W*=2)for(uint32_t H=1;H<=4096;H*=2){
        uint32_t n=1,largest=W>H?W:H;while(largest>1u){largest/=2u;++n;}
        for(uint32_t u=1;u<=4;++u){one(W,H,1,u,0);if(n<=12&&n>1)one(W,H,n,u,0);}
        for(uint32_t u=8;u<=16;u*=2){one(W,H,1,u,1);if(n<=12&&n>1)one(W,H,n,u,1);}
    }
    reject(0,8,1,0,4,0);reject(8,0,1,0,4,0);reject(3,4,1,0,4,0);reject(8192,4,1,0,4,0);
    reject(4096,4096,13,0,4,0);reject(128,128,7,0,16,1);reject(128,128,8,8,16,1);
    reject(128,128,0,0,16,1);reject(128,128,8,0,4,1);reject(128,128,8,0,8,0);
    reject(1,1,2,0,4,0);reject(8,8,1,0,0,0);
    assert(!duke_mip_layout(8,8,1,0,4,0,0));++rejected;
    duke_mip_layout_t m={};assert(duke_mip_layout(128,128,8,7,16,1,&m));
    assert(m.total==21872&&m.bytes==16&&m.offset==21856);
    printf("PASS %u layouts / %u levels / %u rejected controls\n",cases,levels_checked,rejected);return 0;
}
