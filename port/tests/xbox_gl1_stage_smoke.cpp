// Standalone native retirement/restaging proof using only synthetic vertices/pixels.
#include <windows.h>
#include <stdint.h>
#include <string.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include "xbox_pbgl_compat.h"
#include "xbox_gl1_resource_receipt.h"
#include "xbox_pbgl_display.h"
#include "xbox_system.h"
extern "C" uint32_t duke_gl1_stage_fixture_retire(void);
extern "C" uint32_t duke_gl1_stage_fixture_bytes(void);
struct receipt_t {
 uint32_t magic[4],version,size,sequence,status,checks,hold;
 uint32_t before_large,after_large,large_bytes,large_physical,large_peak,large_allocs;
 uint32_t before_retire,after_retire,retired,second_retire,retire_live,retire_peak,retire_allocs;
 uint32_t before_texture,after_texture,texture_a,texture_b,texture_uploads;
 uint32_t after_small,small_bytes,small_physical,after_index,index_bytes,index_physical;
 uint32_t read_large,read_small,read_index,read_gap,after_delete,after_final_retire,closed;
};
static_assert(sizeof(receipt_t)==164,"receipt size");
extern "C" {
alignas(16) volatile receipt_t duke_gl1_stage_smoke={
 {0x454b5544,0x47415453,0x314c4758,0x54504352},1,sizeof(receipt_t),0,0,0,0
};
}
static bool check(bool ok) {
 auto&r=duke_gl1_stage_smoke;
 if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;
}
struct vertex_t {float xyz[3],uv[2];};
static vertex_t vertices[2916]; // 58,320 tightly packed staged bytes (15 pages)
static const vertex_t corners[6]={
 {{80,100,0},{0,0}},{{280,100,0},{1,0}},{{180,380,0},{0.5f,1}},
 {{360,100,0},{0,0}},{{560,100,0},{1,0}},{{460,380,0},{0.5f,1}}
};
static unsigned char pixels[256*256*4];
static const unsigned char red[4]={255,0,0,255};
static uint32_t read_color(int x,int y){
 unsigned char p[4]={};port_xbox_gl1_read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
 return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static void bind(GLuint id) {
 port_xbox_gl1_bind(GL_TEXTURE_2D,id);
 port_xbox_gl1_expect_mips(false);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
}
static bool run(){
 auto &r=duke_gl1_stage_smoke;const volatile resource_receipt_t &n=duke_xbox_resource_receipt;
 if(!check(port_xbox_system_start()&&port_xbox_gl1_open(640,480)))return false;
 port_xbox_gl1_reset_clients();
 for(unsigned i=0;i<2916;++i)vertices[i]=corners[0];
 memcpy(vertices,corners,sizeof(corners));
 for(unsigned i=0;i<sizeof(pixels);i+=4){pixels[i]=0;pixels[i+1]=255;pixels[i+2]=0;pixels[i+3]=255;}
 GLuint ids[2]={};glGenTextures(2,ids);
 if(!check(glGetError()==GL_NO_ERROR&&ids[0]&&ids[1]&&ids[0]!=ids[1]))return false;
 r.texture_a=ids[0];r.texture_b=ids[1];bind(ids[0]);
 port_xbox_gl1_image(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,red);
 if(!check(n.status==3&&n.id==ids[0]))return false;
 glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
 glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
 port_xbox_gl1_vertex(3,GL_FLOAT,sizeof(vertex_t),vertices[0].xyz);
 port_xbox_gl1_texcoord(2,GL_FLOAT,sizeof(vertex_t),vertices[0].uv);
 port_xbox_gl1_enable_client(GL_VERTEX_ARRAY);port_xbox_gl1_enable_client(GL_TEXTURE_COORD_ARRAY);
 r.before_large=port_xbox_gl1_free_pages();
 port_xbox_gl1_arrays(GL_TRIANGLES,0,2916);
 r.read_large=read_color(180,180);r.after_large=port_xbox_gl1_free_pages();
 r.large_bytes=n.staging_live;r.large_peak=n.staging_peak;r.large_allocs=n.staging_allocations;
 r.large_physical=duke_gl1_stage_fixture_bytes();
 if(!check((r.read_large&0xffffffu)==0xffu&&r.large_bytes==58320&&r.large_peak==58320&&
 r.large_allocs==1&&r.large_physical==61440&&r.before_large-r.after_large==15))return false;
 if(!check(port_xbox_gl1_present(true)))return false;
 r.before_retire=port_xbox_gl1_free_pages();r.retired=duke_gl1_stage_fixture_retire();
 r.after_retire=port_xbox_gl1_free_pages();r.retire_live=n.staging_live;r.retire_peak=n.staging_peak;r.retire_allocs=n.staging_allocations;
 r.second_retire=duke_gl1_stage_fixture_retire();
 if(!check(r.retired==61440&&r.after_retire-r.before_retire==15&&!r.second_retire&&!r.retire_live&&
 r.retire_peak==r.large_peak&&r.retire_allocs==1&&!duke_gl1_stage_fixture_bytes()&&
 port_xbox_gl1_free_pages()==r.after_retire))return false;
 // Same CPU array registrations and texture A remain intact. Allocate genuine
 // distinct persistent texture now, then smaller draw must lazily rebind.
 bind(ids[1]);r.before_texture=port_xbox_gl1_free_pages();
 port_xbox_gl1_image(GL_TEXTURE_2D,0,GL_RGBA8,256,256,0,GL_BGRA,GL_UNSIGNED_BYTE,pixels);
 r.after_texture=port_xbox_gl1_free_pages();r.texture_uploads=n.completed;
 if(!check(n.status==3&&n.id==ids[1]&&n.completed==2&&!n.staging_live&&
 r.before_texture-r.after_texture==64&&glIsTexture(ids[0])&&glIsTexture(ids[1])))return false;
 glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 port_xbox_gl1_arrays(GL_TRIANGLES,0,3);r.read_small=read_color(180,180);
 r.small_bytes=n.staging_live;r.small_physical=duke_gl1_stage_fixture_bytes();r.after_small=port_xbox_gl1_free_pages();
 if(!check((r.read_small&0xffffffu)==0x00ff00u&&r.small_bytes==80&&r.small_physical==4096&&
 r.after_texture-r.after_small==1&&n.staging_allocations==2))return false;
 port_xbox_gl1_bind(GL_TEXTURE_2D,ids[0]);const GLushort indices[3]={3,4,5};
 port_xbox_gl1_elements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,indices);
 r.read_index=read_color(460,180);r.read_gap=read_color(320,180);
 r.index_bytes=n.staging_live;r.index_physical=duke_gl1_stage_fixture_bytes();r.after_index=port_xbox_gl1_free_pages();
 if(!check((r.read_index&0xffffffu)==0xffu&&(r.read_gap&0xffffffu)==0xff0000u&&r.index_bytes==128&&
 r.index_physical==4096&&r.after_index==r.after_small&&
#if defined(DUKEMP_XBOX_STAGE_CAPACITY)
 n.staging_allocations==2&&
#else
 n.staging_allocations==3&&
#endif
 n.staging_peak==r.large_peak))return false;
 if(!check(port_xbox_gl1_present(true)))return false;
 port_xbox_gl1_delete(2,ids);r.after_delete=port_xbox_gl1_free_pages();
 if(!check(!glIsTexture(ids[0])&&!glIsTexture(ids[1])&&r.after_delete-r.after_index==65))return false;
 if(!check(duke_gl1_stage_fixture_retire()==4096))return false;
 r.after_final_retire=port_xbox_gl1_free_pages();
 if(!check(r.after_final_retire-r.after_delete==1&&!n.staging_live&&!duke_gl1_stage_fixture_bytes()))return false;
 port_xbox_gl1_release_clients();port_xbox_gl1_close();r.closed=port_xbox_gl1_free_pages();
 return check(!port_xbox_gl1_live()&&r.closed>r.after_final_retire);
}
int main(){
 auto &r=duke_gl1_stage_smoke;r.status=3;
 bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);
 for(;;)Sleep(1000);
}
