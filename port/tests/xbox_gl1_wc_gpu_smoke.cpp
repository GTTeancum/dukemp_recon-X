// Actual legal regular vertex/color WC stage parity. No textures, UV or game data.
#include <windows.h>
#include <stdint.h>
#include <string.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include "xbox_pbgl_compat.h"
#include "xbox_pbgl_display.h"
#include "xbox_gl1_resource_receipt.h"
#include "xbox_system.h"
extern "C" uint32_t duke_wc_gpu_stage_bytes(void);
extern "C" uint32_t duke_wc_gpu_stage_aligned(void);
extern "C" int duke_wc_gpu_stage_match(uint32_t,const void*,uint32_t);
#ifndef DUKE_WC_GPU_ARM
#error "explicit fixture arm required"
#endif
enum{N=392,ROWS=10};
struct row_t{uint32_t first,count,kind,stride,eligible,logical,physical,free_pages,allocs,rgb[3];};
struct receipt_t{
 uint32_t magic[4],version,size,seq,status,checks,hold,arm,rows,draws,presents,reads,eligible,
  staged_bytes,immutable_bytes,alloc_before,alloc_final,logical_final,physical_final,free_before_release,
  free_after_release,closed,error;
 row_t row[ROWS];
};
static_assert(sizeof(receipt_t)==584&&sizeof(row_t)==48,"WC GPU receipt ABI");
extern "C" {alignas(16) volatile receipt_t duke_wc_gpu={
 {0x454b5544,0x47504357,0x314c4758,0x54504352},1,sizeof(receipt_t),0,0,0,0,DUKE_WC_GPU_ARM};}
static volatile receipt_t&r=duke_wc_gpu;
struct vertex_t{float xyz[3];uint32_t guard;unsigned char rgba[4];uint32_t tail;};
static_assert(sizeof(vertex_t)==24,"strided source ABI");
alignas(16) static float pos[N][3],saved_pos[N][3];
alignas(16) static unsigned char color[N][4],saved_color[N][4];
alignas(16) static vertex_t strided[N],saved_strided[N];
alignas(16) static GLushort index_data[384],saved_indices[384];
static bool ck(bool ok){if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;}
static bool gl_ok(){r.error=glGetError();return ck(!r.error);}
static void vertex(unsigned i,float x,float y,uint32_t rgb){
 pos[i][0]=x;pos[i][1]=y;pos[i][2]=0;
 color[i][0]=(unsigned char)rgb;color[i][1]=(unsigned char)(rgb>>8);
 color[i][2]=(unsigned char)(rgb>>16);color[i][3]=255;
}
static void tri(unsigned i,float x,uint32_t rgb){
 vertex(i,x-100,100,rgb);vertex(i+1,x+100,100,rgb);vertex(i+2,x,380,rgb);
}
static void fill(unsigned first,unsigned count,bool swap){
 for(unsigned i=0;i<N;++i)vertex(i,-1000,-1000,0xffffffu);
 const uint32_t final=swap?0x0000ffu:0xff0000u,old=swap?0xff0000u:0x0000ffu;
 for(unsigned j=0;j+6<count;j+=3)tri(first+j,180,old);
 if(count>=6){tri(first+count-6,180,final);tri(first+count-3,460,0x00ff00u);}
 else tri(first,180,final);
 for(unsigned i=0;i<N;++i){
  memcpy(strided[i].xyz,pos[i],12);memcpy(strided[i].rgba,color[i],4);
  strided[i].guard=0x89abc000u+i;strided[i].tail=0x54321000u+i;
 }
 for(unsigned i=0;i<384;++i)index_data[i]=(GLushort)i;
 memcpy(saved_pos,pos,sizeof(pos));memcpy(saved_color,color,sizeof(color));
 memcpy(saved_strided,strided,sizeof(strided));memcpy(saved_indices,index_data,sizeof(index_data));
}
static bool immutable(){
 if(!ck(!memcmp(pos,saved_pos,sizeof(pos))&&!memcmp(color,saved_color,sizeof(color))&&
        !memcmp(strided,saved_strided,sizeof(strided))&&!memcmp(index_data,saved_indices,sizeof(index_data))))return false;
 r.immutable_bytes+=sizeof(pos)+sizeof(color)+sizeof(strided)+sizeof(index_data);return true;
}
// kind0 packed direct, kind1 legal strided fallback, kind2 base-zero packed indexed.
static bool one(unsigned row,unsigned first,unsigned count,unsigned kind,bool swap,unsigned expected_eligible){
 fill(first,count,swap);volatile row_t&z=r.row[row];z.first=first;z.count=count;z.kind=kind;
 z.stride=kind==1?sizeof(vertex_t):0;
 if(kind==1){
  port_xbox_gl1_vertex(3,GL_FLOAT,sizeof(vertex_t),strided[0].xyz);
  port_xbox_gl1_color(4,GL_UNSIGNED_BYTE,sizeof(vertex_t),strided[0].rgba);
 }else{
  port_xbox_gl1_vertex(3,GL_FLOAT,0,pos);
  port_xbox_gl1_color(4,GL_UNSIGNED_BYTE,0,color);
 }
 glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 if(kind==2)port_xbox_gl1_elements(GL_TRIANGLES,count,GL_UNSIGNED_SHORT,index_data);
 else port_xbox_gl1_arrays(GL_TRIANGLES,first,count);
 ++r.draws;glFinish();if(!gl_ok())return false;
 const uint32_t vb=count*12u,cb=count*4u,co=(vb+15u)&~15u;
 const uint32_t needed=co+((cb+15u)&~15u),maximum=row<7?1536u:6144u;
 z.logical=duke_xbox_resource_receipt.staging_live;z.physical=duke_wc_gpu_stage_bytes();
 z.free_pages=port_xbox_gl1_free_pages();z.allocs=duke_xbox_resource_receipt.staging_allocations;
 if(!ck(z.logical==maximum&&needed<=maximum&&z.physical==(row<7?4096u:8192u)&&
        z.allocs==r.alloc_before+(row<7?1u:2u)&&duke_wc_gpu_stage_aligned()))return false;
 // Validate actual input alignment and full packed byte extent for each active attribute.
 unsigned eligible=0;
 if(kind!=1){
  if(vb>=64u&&!((uintptr_t)(pos+first)&15u))++eligible;
  if(cb>=64u&&!((uintptr_t)(color+first)&15u))++eligible;
 }
 z.eligible=eligible;if(!ck(eligible==expected_eligible))return false;r.eligible+=eligible;
 if(!ck(duke_wc_gpu_stage_match(0,pos+first,vb))||!ck(duke_wc_gpu_stage_match(co,color+first,cb)))return false;
 r.staged_bytes+=vb+cb;
 const unsigned xs[]={180,460,320};
 const uint32_t expected[]={swap?0x0000ffu:0xff0000u,count>=6?0x00ff00u:0,0};
 for(unsigned j=0;j<3;++j){
  unsigned char pix[4]={};glReadPixels(xs[j],180,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pix);
  z.rgb[j]=(uint32_t)pix[0]|((uint32_t)pix[1]<<8)|((uint32_t)pix[2]<<16);
  if(!gl_ok()||!ck(z.rgb[j]==expected[j]))return false;++r.reads;
 }
 if(!immutable()||!ck(port_xbox_gl1_present(true))||!gl_ok())return false;
 ++r.presents;++r.rows;return true;
}
static bool run(){
 if(!ck(port_xbox_system_start())||!ck(port_xbox_gl1_open(640,480)))return false;
 port_xbox_gl1_reset_clients();
 glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
 glDisable(GL_BLEND);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glClearColor(0,0,0,1);
 // Exactly one legal enable of each regular array; no texture-coordinate client state.
 port_xbox_gl1_enable_client(GL_VERTEX_ARRAY);port_xbox_gl1_enable_client(GL_COLOR_ARRAY);
 if(!gl_ok())return false;
 r.alloc_before=duke_xbox_resource_receipt.staging_allocations;
 if(!one(0,0,96,0,false,2)||!one(1,1,96,0,true,0)||!one(2,4,96,0,false,2)||
    !one(3,4,96,1,true,0)||!one(4,0,6,0,false,1)||!one(5,1,3,0,true,0)||
    !one(6,0,96,2,true,2)||!one(7,0,384,0,false,2)||!one(8,1,384,0,true,0)||
    !one(9,4,384,0,false,2))return false;
 r.alloc_final=duke_xbox_resource_receipt.staging_allocations;
 r.logical_final=duke_xbox_resource_receipt.staging_live;r.physical_final=duke_wc_gpu_stage_bytes();
 if(!ck(r.alloc_final==r.alloc_before+2&&r.logical_final==6144&&r.physical_final==8192))return false;
 port_xbox_gl1_disable_client(GL_COLOR_ARRAY);port_xbox_gl1_disable_client(GL_VERTEX_ARRAY);
 if(!gl_ok())return false;
 r.free_before_release=port_xbox_gl1_free_pages();port_xbox_gl1_release_clients();
 r.free_after_release=port_xbox_gl1_free_pages();
 if(!gl_ok()||!ck(r.free_after_release==r.free_before_release+2&&!duke_wc_gpu_stage_bytes()&&
                  !duke_xbox_resource_receipt.staging_live))return false;
 port_xbox_gl1_close();r.closed=!port_xbox_gl1_live();return ck(r.closed!=0);
}
int main(){r.status=3;const bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
