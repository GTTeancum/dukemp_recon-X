// Actual borrowed contiguous vertex owner; generated synthetic texture content.
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <pbkit/pbkit.h>
#include <pbgl.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"
#include "xbox_pbgl_compat.h"
#include "xbox_gl1_resource_receipt.h"
extern "C" int duke_pbkit_color_request(unsigned),duke_pbgl_small_request(unsigned);
extern "C" uint32_t duke_pbgl_owner_storage(GLuint,uint32_t[6]),duke_pbgl_owner_absent(GLuint);
extern "C" void *duke_pbgl_stage_borrow(uint32_t);
extern "C" int duke_pbgl_stage_borrow_info(const void*,uint32_t[3]),duke_pbgl_stage_borrow_release(const void*);
struct growth_t{uint32_t magic[4],version,size,seq,status,first,count,bytes,old_logical,old_capacity,free_before,free_released,free_after,current_capacity,allocations;};
extern "C" volatile growth_t duke_xbox_stage_growth_receipt;
struct receipt_t{uint32_t magic[4],version,size,seq,status,checks,hold,before,after_borrow,after_delete,after_release,draw_before,draw_after,draw_capacity,draw_bytes,gpu,read_checks,closed;};
static_assert(sizeof(receipt_t)==84,"shared stage fixture ABI");
extern "C" {alignas(16) volatile receipt_t duke_shared_vertex_stage_fixture={{0x454b5544,0x47545356,0x314c4758,0x54504352},1,sizeof(receipt_t)};}
static volatile receipt_t&r=duke_shared_vertex_stage_fixture;
static bool ck(bool b){++r.checks;if(!b){r.hold=r.checks;return false;}return true;}
static unsigned char pattern[512],got[512];
static void fill(unsigned n,unsigned tag){for(unsigned i=0;i<n;++i){pattern[i*4]=(unsigned char)tag;pattern[i*4+1]=0;pattern[i*4+2]=0;pattern[i*4+3]=255;}}
static bool image(GLuint id,unsigned w,unsigned h,unsigned tag){
 fill(w*h,tag);port_xbox_gl1_bind(GL_TEXTURE_2D,id);port_xbox_gl1_expect_mips(false);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 port_xbox_gl1_image(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pattern);return ck(glGetError()==GL_NO_ERROR);
}
static bool read(GLuint id,unsigned w,unsigned h,unsigned tag){fill(w*h,tag);port_xbox_gl1_bind(GL_TEXTURE_2D,id);glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,got);if(!ck(glGetError()==GL_NO_ERROR&&!memcmp(got,pattern,w*h*4)))return false;++r.read_checks;return true;}
struct vertex{float xyz[3],uv[2];};
static const vertex v[6]={{{80,100,0},{0,0}},{{280,100,0},{1,0}},{{180,380,0},{0.5f,1}},{{360,100,0},{0,0}},{{560,100,0},{1,0}},{{460,380,0},{0.5f,1}}};
static bool run(){
 if(!ck(port_xbox_system_start()&&duke_pbgl_small_request(1)&&duke_pbkit_color_request(2)))return false;
 pb_size(256u*1024u);if(!ck(port_xbox_gl1_open(640,480)))return false;
 port_xbox_gl1_reset_clients();GLuint ids[3]={};glGenTextures(3,ids);
 if(!image(ids[0],8,16,127)||!image(ids[1],4,4,255)||!image(ids[2],4,4,64))return false;
 uint32_t o[6]={},s[3]={};if(!ck(duke_pbgl_owner_storage(ids[0],o)&&o[0]==2&&o[3]==512&&o[4]==1&&o[5]==4096))return false;
 r.before=port_xbox_gl1_free_pages();void*p=duke_pbgl_stage_borrow(300);
 if(!ck(p&&duke_pbgl_stage_borrow_info(p,s)&&s[0]==512&&s[1]==4096&&!s[2]&&!duke_pbgl_stage_borrow(160)&&!duke_pbgl_stage_borrow_info((unsigned char*)p+4,s)))return false;
 memset(p,0xa5,300);r.after_borrow=port_xbox_gl1_free_pages();
 if(!ck(r.before==r.after_borrow&&duke_pbgl_owner_storage(ids[0],o)&&o[4]==2&&!o[5])||!read(ids[0],8,16,127))return false;
 port_xbox_gl1_delete(1,ids);r.after_delete=port_xbox_gl1_free_pages();
 if(!ck(r.after_delete==r.after_borrow&&duke_pbgl_owner_absent(ids[0])&&duke_pbgl_stage_borrow_info(p,s)&&s[2]==4096))return false;
 for(unsigned i=0;i<300;++i)if(!ck(((unsigned char*)p)[i]==0xa5))return false;
 if(!ck(duke_pbgl_stage_borrow_release(p)&&!duke_pbgl_stage_borrow_info(p,s)))return false;
 r.after_release=port_xbox_gl1_free_pages();if(!ck(r.after_release==r.after_delete+1))return false;
 glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT);
 port_xbox_gl1_bind(GL_TEXTURE_2D,ids[1]);port_xbox_gl1_vertex(3,GL_FLOAT,sizeof(vertex),v[0].xyz);port_xbox_gl1_texcoord(2,GL_FLOAT,sizeof(vertex),v[0].uv);port_xbox_gl1_enable_client(GL_VERTEX_ARRAY);port_xbox_gl1_enable_client(GL_TEXTURE_COORD_ARRAY);
 r.draw_before=port_xbox_gl1_free_pages();port_xbox_gl1_arrays(GL_TRIANGLES,0,6);r.draw_after=port_xbox_gl1_free_pages();
 const auto&g=duke_xbox_stage_growth_receipt;r.draw_capacity=g.current_capacity;r.draw_bytes=g.bytes;
 if(!ck(g.status==6&&g.bytes==128&&g.current_capacity==256&&g.free_before==g.free_after&&r.draw_before==r.draw_after&&g.allocations==0))return false;
 unsigned char pix[4]={};port_xbox_gl1_read(180,180,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pix);r.gpu=pix[0]|((unsigned)pix[1]<<8)|((unsigned)pix[2]<<16);
 if(!ck(r.gpu==255)||!read(ids[1],4,4,255)||!read(ids[2],4,4,64))return false;
 port_xbox_gl1_delete(2,ids+1);port_xbox_gl1_release_clients();port_xbox_gl1_close();r.closed=(!port_xbox_gl1_live()&&duke_pbgl_small_request(0));return ck(r.closed);
}
int main(){r.status=3;bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
