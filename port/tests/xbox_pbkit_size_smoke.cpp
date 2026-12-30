// Standalone actual native PBKit sizing/lifecycle qualification. No game/media.
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <pbkit/pbkit.h>
#include <pbgl.h>
#include <GL/gl.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"

struct push_note_t {
 uint32_t magic[4],version,size,sequence,status,epochs,nominal_bytes,request_bytes,
 blocks,resets,software_head_returns,invalid,overruns,latest_end,latest_block,
 epoch_peak_end,all_peak_end,all_peak_block,max_reset_entry,published;
};
static_assert(sizeof(push_note_t)==92,"push ABI");
extern "C" volatile push_note_t duke_pbkit_push_highwater;
extern "C" uint32_t duke_pbkit_push_allocation_bytes(void);
struct cycle_t {
 uint32_t nominal,before,opened,allocated,drawn,freed,closed,actual_bytes,
 epoch,peak,all_reset_peak,blocks,resets,returns,readbacks,draw_calls,presents;
 uint32_t rgb[3];
};
struct receipt_t {
 uint32_t magic[4],version,size,sequence,status,checks,hold,cycles;
 cycle_t row[4];
};
static_assert(sizeof(cycle_t)==80&&sizeof(receipt_t)==364,"receipt ABI");
extern "C" {
alignas(16) volatile receipt_t duke_pbkit_size_smoke={
 {0x454b5544,0x455a4953,0x314b4250,0x54504352},1,sizeof(receipt_t),0,0,0,0,0,{}
};
}
static bool check(bool yes) {
 auto &r=duke_pbkit_size_smoke;
 if(!yes){r.hold=r.checks+1;return false;}
 ++r.checks;return true;
}
static bool note(push_note_t &n) {
 const volatile push_note_t &s=duke_pbkit_push_highwater;
 uint32_t seq=__atomic_load_n(&s.sequence,__ATOMIC_ACQUIRE);
 const volatile unsigned char *in=(const volatile unsigned char*)&s;
 unsigned char *out=(unsigned char*)&n;
 for(unsigned i=0;i<sizeof(n);++i)out[i]=in[i];
 uint32_t end=__atomic_load_n(&s.sequence,__ATOMIC_ACQUIRE);
 return seq==end&&seq==n.sequence&&seq&&!(seq&1)&&n.magic[0]==0x454b5544&&
 n.magic[1]==0x48535550&&n.magic[2]==0x314b4250&&n.magic[3]==0x54504352&&
 n.version==1&&n.size==sizeof(n)&&n.status==1&&!n.invalid&&!n.overruns;
}
struct vertex {float x,y,z,u,v;};
static const vertex verts[]={
 {80,100,0,0,0},{280,100,0,1,0},{280,380,0,1,1},
 {80,100,0,0,0},{280,380,0,1,1},{80,380,0,0,1},
 {360,100,0,0,0},{560,100,0,1,0},{560,380,0,1,1},
 {360,100,0,0,0},{560,380,0,1,1},{360,380,0,0,1}
};
static const unsigned char red[]={255,0,0,255},green[]={0,255,0,255};
static bool read_pixel(int x,int y,uint32_t expected,volatile uint32_t &actual) {
 unsigned char p[4]={};
 glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
 actual=(uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
 return glGetError()==GL_NO_ERROR&&(actual&0xffffffu)==expected;
}
static bool cycle(unsigned i,uint32_t nominal) {
 auto &c=duke_pbkit_size_smoke.row[i];c.nominal=nominal;
 push_note_t prior={},n={};
 if(i&& !check(note(prior)))return false;
 c.before=port_xbox_gl1_free_pages();
 if(!check(c.before&&!port_xbox_gl1_live()))return false;
 pb_size(nominal); // documented public setter, before actual owner initialization
 if(!check(port_xbox_gl1_open(640,480)))return false;
 c.opened=port_xbox_gl1_free_pages();
 c.actual_bytes=duke_pbkit_push_allocation_bytes();
 if(!check(note(n)&&n.epochs==i+1&&n.nominal_bytes==nominal&&
 n.request_bytes==nominal+8192&&c.actual_bytes==n.request_bytes))return false;
 c.epoch=n.epochs;
 vertex *v=(vertex*)pbgl_alloc(sizeof(verts));
 if(!check(v!=nullptr))return false;
 memcpy(v,verts,sizeof(verts));
 GLuint ids[2]={};glGenTextures(2,ids);
 if(!check(glGetError()==GL_NO_ERROR&&ids[0]&&ids[1]&&ids[0]!=ids[1]))return false;
 for(unsigned j=0;j<2;++j){
  glBindTexture(GL_TEXTURE_2D,ids[j]);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,j?green:red);
  if(!check(glGetError()==GL_NO_ERROR&&glIsTexture(ids[j])))return false;
 }
 c.allocated=port_xbox_gl1_free_pages();
 glViewport(0,0,640,480);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
 glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
 glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_TEXTURE_COORD_ARRAY);
 glVertexPointer(3,GL_FLOAT,sizeof(vertex),&v->x);
 glTexCoordPointer(2,GL_FLOAT,sizeof(vertex),&v->u);
 if(!check(glGetError()==GL_NO_ERROR))return false;
 for(unsigned f=0;f<6;++f){
  glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  for(unsigned j=0;j<128;++j){
   glBindTexture(GL_TEXTURE_2D,ids[0]);glDrawArrays(GL_TRIANGLES,0,6);
   glBindTexture(GL_TEXTURE_2D,ids[1]);glDrawArrays(GL_TRIANGLES,6,6);
   c.draw_calls+=2;
   // No additional GPU operation: observe only the already-published source
   // pointer metadata. Hold conservatively rather than knowingly fill it.
   if(!(j&15)&&!check(note(n)&&n.epoch_peak_end+8192u<nominal))return false;
  }
  glFinish();
  if(!check(glGetError()==GL_NO_ERROR&&
    read_pixel(180,240,0x0000ff,c.rgb[0])&&
    read_pixel(460,240,0x00ff00,c.rgb[1])&&
    read_pixel(320,240,0xff0000,c.rgb[2])))return false;
  c.readbacks+=3;
  if(!check(port_xbox_gl1_present(true)))return false;
  ++c.presents;
 }
 c.drawn=port_xbox_gl1_free_pages();
 glDisableClientState(GL_TEXTURE_COORD_ARRAY);glDisableClientState(GL_VERTEX_ARRAY);
 glDisable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,0);glFinish();
 glDeleteTextures(2,ids);pbgl_free(v);glFinish();
 if(!check(glGetError()==GL_NO_ERROR&&!glIsTexture(ids[0])&&!glIsTexture(ids[1])))return false;
 c.freed=port_xbox_gl1_free_pages();
 if(!check(note(n)&&n.epoch_peak_end+8192u<nominal&&n.max_reset_entry+4u<nominal&&
 n.blocks>=prior.blocks&&n.resets>=prior.resets&&n.software_head_returns>=prior.software_head_returns))return false;
 c.peak=n.epoch_peak_end;c.all_reset_peak=n.max_reset_entry;
 c.blocks=n.blocks-prior.blocks;c.resets=n.resets-prior.resets;c.returns=n.software_head_returns-prior.software_head_returns;
 if(!check(c.blocks&&c.resets&&c.returns&&c.readbacks==18&&c.draw_calls==1536&&c.presents==6))return false;
 port_xbox_gl1_close();
 c.closed=port_xbox_gl1_free_pages();
 if(!check(!port_xbox_gl1_live()&&!duke_pbkit_push_allocation_bytes()&&c.closed>c.freed))return false;
 ++duke_pbkit_size_smoke.cycles;return true;
}
static int32_t cost(const volatile cycle_t &c){return (int32_t)c.before-(int32_t)c.opened;}
static bool near(int32_t x,int32_t y){return x>=y-1&&x<=y+1;}
int main(){
 auto &r=duke_pbkit_size_smoke;
 bool ok=check(port_xbox_system_start());
 const uint32_t sizes[4]={512u*1024u,512u*1024u,256u*1024u,512u*1024u};
 for(unsigned i=0;i<4&&ok;++i)ok=cycle(i,sizes[i]);
 if(ok) {
  // First cycle is warm-up; compare two independent warmed 512 controls.
  // Exact own allocation query is mandatory; +/-1 only for whole-mode OS
  // overhead, retained raw page counts distinguish the two.
  ok=check(r.cycles==4&&r.row[1].actual_bytes==532480&&r.row[2].actual_bytes==270336&&
  r.row[3].actual_bytes==532480&&r.row[1].actual_bytes-r.row[2].actual_bytes==64u*4096u&&
  near(cost(r.row[1])-cost(r.row[2]),64)&&near(cost(r.row[3])-cost(r.row[2]),64)&&
  near(cost(r.row[1]),cost(r.row[3])))&&
  check(near((int32_t)r.row[1].closed,(int32_t)r.row[1].before)&&
  near((int32_t)r.row[2].closed,(int32_t)r.row[2].before)&&
  near((int32_t)r.row[3].closed,(int32_t)r.row[3].before));
 }
 r.status=ok?1:2;__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);
 for(;;)Sleep(1000);
}
