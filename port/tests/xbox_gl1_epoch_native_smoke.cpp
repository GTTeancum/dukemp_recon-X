// Detached native A/B: synthetic source arrays only, no game/media.
#include <windows.h>
#include <stdint.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include "xbox_pbgl_compat.h"
#include "xbox_gl1_resource_receipt.h"
#include "xbox_pbgl_display.h"
#include "xbox_system.h"
extern "C" uint32_t duke_gl1_stage_fixture_retire(void);
extern "C" uint32_t duke_gl1_stage_fixture_bytes(void);
extern "C" void duke_gl1_stage_epoch_fixture_stats(uint32_t out[6]);
#if defined(DUKEMP_XBOX_STAGE_APPEND_EPOCH) && DUKEMP_XBOX_STAGE_APPEND_EPOCH
static constexpr uint32_t mode=1;
#else
static constexpr uint32_t mode=0;
#endif
struct receipt_t {
 uint32_t magic[4],version,size,sequence,status,checks,hold,variant;
 uint32_t phase,reads,mismatch,draws,fences,appends,grows,cursor,capacity;
 uint32_t small_pages,same_pages,big_pages,retired_pages,release_delta;
 uint32_t before_open,after_open,first_closed,second_closed,final_allocs,peak;
};
static_assert(sizeof(receipt_t)==124,"stage epoch fixture receipt");
extern "C" {
alignas(16) volatile receipt_t duke_gl1_stage_epoch_smoke={
 {0x454b5544,0x504f4345,0x314c4758,0x54504352},1,sizeof(receipt_t)
};
}
static const volatile resource_receipt_t &owner=duke_xbox_resource_receipt;
static bool ck(bool ok){
 auto &r=duke_gl1_stage_epoch_smoke;
 if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;
}
struct vertex_t {float xyz[3],uv[2];};
static vertex_t v[300];
static GLuint tex;
static constexpr uint32_t red=0x0000ff,green=0x00ff00,blue=0xff0000;
static void poison(void *p,size_t bytes){
 volatile unsigned char *q=(volatile unsigned char*)p;
 for(size_t i=0;i<bytes;++i)q[i]=0;
}
static void triangle(unsigned at,float x,float y,float w,float u){
 v[at]={{x-w,y-18,0},{u,0.5f}};
 v[at+1]={{x+w,y-18,0},{u,0.5f}};
 v[at+2]={{x,y+18,0},{u,0.5f}};
}
static void identity(){glMatrixMode(GL_MODELVIEW);glLoadIdentity();}
static void clear(){identity();glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
static bool open(){
 if(!ck(port_xbox_gl1_open(640,480)))return false;
 port_xbox_gl1_reset_clients();tex=0;
 glGenTextures(1,&tex);
 if(!ck(tex!=0&&glGetError()==GL_NO_ERROR))return false;
 port_xbox_gl1_bind(GL_TEXTURE_2D,tex);port_xbox_gl1_expect_mips(false);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 const unsigned char colors[8]={255,0,0,255,0,255,0,255};
 port_xbox_gl1_image(GL_TEXTURE_2D,0,GL_RGBA8,2,1,0,GL_RGBA,GL_UNSIGNED_BYTE,colors);
 if(!ck(owner.status==3&&owner.id==tex))return false;
 glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
 glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
 port_xbox_gl1_vertex(3,GL_FLOAT,sizeof(vertex_t),v[0].xyz);
 port_xbox_gl1_texcoord(2,GL_FLOAT,sizeof(vertex_t),v[0].uv);
 port_xbox_gl1_enable_client(GL_VERTEX_ARRAY);port_xbox_gl1_enable_client(GL_TEXTURE_COORD_ARRAY);
 clear();return ck(glGetError()==GL_NO_ERROR);
}
static bool color(int x,int y,uint32_t expected){
 unsigned char p[4]={};
 port_xbox_gl1_read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
 uint32_t got=p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16;
 auto &r=duke_gl1_stage_epoch_smoke;++r.reads;
 if(got!=expected)++r.mismatch;
 return ck(got==expected);
}
static bool stats(uint32_t draws,uint32_t fences,uint32_t grows,uint32_t cap){
 uint32_t a[6]={};duke_gl1_stage_epoch_fixture_stats(a);auto&r=duke_gl1_stage_epoch_smoke;
 r.draws=a[0];r.fences=a[1];r.appends=a[2];r.grows=a[3];r.cursor=a[4];r.capacity=a[5];
 return ck(a[0]==draws&&a[1]==(mode?fences:draws)&&a[2]==(mode?draws-fences:0)&&
           a[3]==grows&&a[5]==cap&&a[4]<=cap&&(!cap||!mode||a[4]>0));
}
static bool batch(unsigned count){
 clear();
 for(unsigned i=0;i<count;++i){
  identity();glTranslatef((float)(i%16u*40u+20u),(float)(i/16u*60u+30u),0);
  triangle(0,0,0,10.0f+(float)(i%5u),((i+i/16u)&1u)?0.75f:0.25f);
  if(i&1u){GLushort ind[3]={0,1,2};port_xbox_gl1_elements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,ind);poison(ind,sizeof(ind));}
  else port_xbox_gl1_arrays(GL_TRIANGLES,0,3);
  poison(v,3*sizeof(vertex_t));
 }
 // Only now finish/read actual numeric values; none between queued draws.
 for(unsigned i=0;i<count;++i)
  if(!color((int)(i%16u*40u+20u),(int)(i/16u*60u+30u),((i+i/16u)&1u)?green:red))return false;
 return color(0,0,blue);
}
static bool close(){
 port_xbox_gl1_delete(1,&tex);
 if(!ck(!glIsTexture(tex)))return false;
 port_xbox_gl1_release_clients();
 if(!ck(!owner.staging_live&&!duke_gl1_stage_fixture_bytes()))return false;
 port_xbox_gl1_close();return ck(!port_xbox_gl1_live());
}
static bool run(){
 auto&r=duke_gl1_stage_epoch_smoke;r.variant=mode;r.phase=1;
 if(!ck(port_xbox_system_start()))return false;
 r.before_open=port_xbox_gl1_free_pages();
 if(!open())return false;
 r.after_open=port_xbox_gl1_free_pages();
 if(!batch(128)||!stats(128,4,1,4096))return false;
 r.small_pages=duke_gl1_stage_fixture_bytes()/4096u;
 if(!ck(r.small_pages==1&&owner.staging_live==80&&owner.staging_allocations==1))return false;
 if(!ck(port_xbox_gl1_present(false)))return false;
 r.phase=2;clear();
 triangle(0,100,100,15,0.25f);triangle(3,300,100,15,0.75f);
 GLushort hi[3]={3,4,5};
 port_xbox_gl1_elements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,hi);poison(hi,sizeof(hi));poison(v,6*sizeof(vertex_t));
 triangle(0,500,100,16,0.25f);port_xbox_gl1_arrays(GL_TRIANGLES,0,3);poison(v,3*sizeof(vertex_t));
 if(!color(100,100,blue)||!color(300,100,green)||!color(500,100,red)||
    !stats(130,5,2,4096))return false;
 r.same_pages=duke_gl1_stage_fixture_bytes()/4096u;
 if(!ck(r.same_pages==1&&owner.staging_live==128&&owner.staging_allocations==1))return false;
 r.phase=3;clear();
 for(unsigned i=0;i<300;++i)v[i]={{-100,-100,0},{0.25f,0.5f}};
 triangle(0,120,180,18,0.75f);
 port_xbox_gl1_arrays(GL_TRIANGLES,0,300);poison(v,sizeof(v));
 triangle(0,450,180,17,0.25f);port_xbox_gl1_arrays(GL_TRIANGLES,0,3);poison(v,3*sizeof(vertex_t));
 if(!stats(132,6,3,8192))return false;
 r.big_pages=duke_gl1_stage_fixture_bytes()/4096u;
 if(!ck(r.big_pages==2&&owner.staging_live==6000&&owner.staging_allocations==2))return false;
 // Retire with real outstanding draw work. The existing fixture owner
 // performs its genuine glFinish before release. Read only afterward.
 uint32_t before=port_xbox_gl1_free_pages(),retired=duke_gl1_stage_fixture_retire();
 r.retired_pages=retired/4096u;r.release_delta=port_xbox_gl1_free_pages()-before;
 if(!ck(retired==8192&&r.release_delta==2&&!owner.staging_live&&!duke_gl1_stage_fixture_bytes())||
    !stats(132,6,3,0)||!color(120,180,green)||!color(450,180,red)||!color(0,0,blue))return false;
 if(!close())return false;
 r.first_closed=port_xbox_gl1_free_pages();
 r.phase=4;
 if(!open()||!batch(40)||!stats(172,8,4,4096))return false;
 if(!ck(owner.staging_live==80&&owner.staging_allocations==3&&owner.staging_peak==6000))return false;
 if(!ck(port_xbox_gl1_present(false))||!close()||!stats(172,8,4,0))return false;
 r.second_closed=port_xbox_gl1_free_pages();r.final_allocs=owner.staging_allocations;r.peak=owner.staging_peak;
 return ck(r.reads==176&&r.mismatch==0);
}
int main(){
 auto&r=duke_gl1_stage_epoch_smoke;r.status=3;
 bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);
 for(;;)Sleep(1000);
}
