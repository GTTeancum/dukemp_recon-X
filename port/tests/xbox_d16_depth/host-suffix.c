
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static unsigned checks;
static void ck(int t){++checks;if(!t){fprintf(stderr,"HOLD %u\n",checks);abort();}}
int main(void){
 duke_depth720_layout_t a={},b={},q={};
 ck(duke_depth720_layout(1280,720,0,&a));
 ck(duke_depth720_layout(1280,720,1,&b));
 ck(a.pitch==5120&&a.logical_bytes==3686400&&a.allocation_bytes==3686400);
 ck(a.zmax==16777215&&a.depth_bits==24&&a.stencil_bits==8&&a.tile_flags==0x84000001);
 ck(b.pitch==2560&&b.logical_bytes==1843200&&b.allocation_bytes==1851392);
 ck(b.zmax==65535&&b.depth_bits==16&&b.stencil_bits==0&&b.tile_flags==0x80000001);
 ck(a.allocation_bytes-b.allocation_bytes==448u*4096u);
 ck(!duke_depth720_layout(640,480,1,&q));ck(!duke_depth720_layout(1280,719,1,&q));
 ck(!duke_depth720_layout(1280,720,2,&q));ck(!duke_depth720_layout(1280,720,1,0));
 for(unsigned i=0;i<65536;++i){
    double z=(double)i/65535.0;uint32_t v=duke_depth16_clear(z);
    ck(v<=65535u&&v==((uint32_t)(z*65535.0)));
    // binary floating normalization may round one lower, never over i
    ck(v<=i&&i-v<=1u);
    if(i<65535){double h=((double)i+0.5)/65535.0;ck(duke_depth16_clear(h)==i);}
 }
 ck(duke_depth16_clear(-1.0)==0&&duke_depth16_clear(0.0)==0&&duke_depth16_clear(1.0)==65535u);
 ck(duke_depth16_clear(2.0)==65535u&&duke_depth16_clear(NAN)==0);
 printf("PASS %u D24 %u/%u D16 %u/%u difference %u pages\n",checks,a.pitch,a.allocation_bytes,b.pitch,b.allocation_bytes,(a.allocation_bytes-b.allocation_bytes)/4096u);
}
