#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "xbox_dxt_opacity_math.h"
#include "xbox_dxt_codec.h"
#include "xbox_pbgl_dxt.h"
constexpr int GL_RGB8=32849,GL_RGBA8=32856;
struct texture_t {unsigned name;int internal,base_width,base_height;unsigned dxt_levels,dxt_mode;port_dxt_opacity_t opacity;texture_t*next;};
struct pixel_plan_t {size_t n;unsigned components;};
static texture_t t[5];static texture_t*textures;
static unsigned actual_mips;
static bool invalid_storage;
static uint32_t port_xbox_gl1_free_pages(){return 123;}
unsigned duke_pbgl_dxt_info(unsigned level,unsigned out[6]){
    if(level>=actual_mips)return 0;out[0]=DUKE_PBGL_DXT5;out[4]=actual_mips;return 1;
}
extern "C" uint32_t duke_pbgl_owner_storage(unsigned id,uint32_t out[6]){
    for(auto&x:t)if(x.name==id){
        size_t p=0,b=0;
        if(!port_xbox_dxt_chain_budget(x.base_width,x.base_height,x.dxt_levels,(port_xbox_dxt_mode)x.dxt_mode,p,b))return 0;
        out[0]=1;out[1]=0;out[2]=(uint32_t)((b+4095u)&~(size_t)4095u);out[3]=(uint32_t)b;out[4]=1;out[5]=out[2];
        if(invalid_storage&&id==2)out[3]++;
        return 1;
    }
    return 0;
}
#include "xbox_dxt_opacity_observer.inc"
static unsigned checks;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u\n",checks);abort();}}
static void init(unsigned i,unsigned mode,int w,int h,unsigned levels){
    t[i]={i+1,mode==1?GL_RGB8:GL_RGBA8,w,h,levels,mode,{},i==4?nullptr:t+i+1};
}
int main(){
    unsigned char p[8]={1,2,3,255,4,5,6,255};pixel_plan_t q={2,4};
    ck(port_dxt_alpha_class(p,2,4)==2);
    p[7]=254;ck(port_dxt_alpha_class(p,2,4)==1);p[7]=255;
    ck(port_dxt_alpha_class(p,2,3)==0&&port_dxt_alpha_class(nullptr,2,4)==0&&port_dxt_alpha_class(p,0,4)==0);
    ck(!port_dxt_level_mask(0)&&!port_dxt_level_mask(13)&&port_dxt_level_mask(12)==4095);
    init(0,5,128,128,8);init(1,5,64,32,1);init(2,1,64,32,1);init(3,5,256,256,1);init(4,1,64,32,1);textures=t;
    for(unsigned i=0;i<8;++i){actual_mips=i+1;ck(opacity_note(t[0],i,q,p,true));ck(port_dxt_opacity_all(t[0].opacity,8)==(i==7));}
    actual_mips=1;p[7]=1;ck(opacity_note(t[1],0,q,p,true));ck(!port_dxt_opacity_all(t[1].opacity,1));p[7]=255;
    opacity_event(true);auto&r=duke_xbox_dxt_opacity_receipt;
    ck(r.status==1&&r.sequence==2&&r.samples==1&&!r.invalid&&!r.note_invalid&&r.free_pages==123);
    ck(r.live_bc1==2&&r.live_bc3==3&&r.complete_bc3==2&&r.known_bc3==2&&r.opaque_bc3==1);
    ck(r.bc3_payload==89456&&r.bc3_physical==94208&&r.opaque_payload==21872&&r.opaque_physical==24576);
    ck(r.bc1_estimate_payload==10936&&r.bc1_estimate_pages==3&&r.saving_pages==3&&r.largest_saving==3);
    ck(r.small_bc1==2&&r.small_bc3==1&&r.small_payload==4096&&r.small_physical==12288&&r.small_classes[2]==2&&r.small_classes[3]==1&&r.small_ideal_pages==2);
    actual_mips=8;p[7]=1;ck(opacity_note(t[0],2,q,p,false));ck(!port_dxt_opacity_all(t[0].opacity,8));
    p[7]=255;ck(opacity_note(t[0],2,q,p,false));ck(!port_dxt_opacity_all(t[0].opacity,8));
    ck(opacity_note(t[0],2,q,p,true));ck(port_dxt_opacity_all(t[0].opacity,8));
    q.components=3;ck(opacity_note(t[0],1,q,p,false));ck(!port_dxt_opacity_all(t[0].opacity,8));q.components=4;
    ck(opacity_note(t[0],1,q,p,true));ck(port_dxt_opacity_all(t[0].opacity,8));
    port_dxt_opacity_t old=t[0].opacity;ck(!port_dxt_opacity_update(t[0].opacity,8,8,8,true,2)&&t[0].opacity.known==old.known&&t[0].opacity.opaque==old.opaque);
    opacity_event(false);ck(r.sequence==2);
    invalid_storage=true;opacity_event(true);ck(r.status==2&&r.invalid==1&&r.opaque_bc3==1);
    invalid_storage=false;textures=t+1;opacity_event(true);ck(r.status==1&&!r.invalid&&r.opaque_bc3==0&&r.saving_pages==0&&r.live_bc3==2);
    opacity_invalidate();ck(r.status==0&&(r.sequence&1u)==0);
    printf("PASS %u opacity/actual-owner-model checks\n",checks);return 0;
}
