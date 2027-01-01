// Genuine SDK-admitted 480/720 color-owner qualification; synthetic numeric geometry.
#include <windows.h>
#include <hal/video.h>
#include <xboxkrnl/xboxkrnl.h>
#include <pbkit/pbkit.h>
#include <pbgl.h>
#include <GL/gl.h>
#include <stdint.h>
#include <string.h>
#include "port.h"
#include "xbox_system.h"
#include "xbox_pbgl_display.h"
extern "C" uint32_t duke_pbkit_color_count(void),duke_pbkit_color_allocation_bytes(void),duke_pbkit_depth_allocation_bytes(void),duke_pbkit_push_allocation_bytes(void),duke_pbkit_dual_state(unsigned);
extern "C" int duke_pbkit_color_request(unsigned);
extern "C" int duke_pbgl_context_retained(void);
extern "C" bool port_xbox_gl1_dual_can_close(void);
struct row_t {uint32_t width,height,bpp,refresh,pitch,colors,debug_bytes,color_bytes,depth_bytes,push_bytes,before,opened,closed,readbacks,presents,vbl_delta,time_us,sent,queued,retired,prior_reads,close_vbl,close_dma;int32_t init_result;};
struct receipt_t {uint32_t magic[4],version,size,sequence,status,checks,hold,encoder,modes,has480,has720,cycles,negative,neg_before,neg_after,neg_phase,neg_sent,neg_context,neg_live,neg_color,neg_depth,neg_push,neg_texture;row_t row[6];};
static_assert(sizeof(receipt_t)==680,"mode receipt");
extern "C" {alignas(16) volatile receipt_t duke_hd_dual_fixture={{0x454b5544,0x4c444448,0x314c4758,0x54504352},1,sizeof(receipt_t)};}
static bool ck(bool x){auto&r=duke_hd_dual_fixture;if(!x){r.hold=r.checks+1;return false;}++r.checks;return true;}
struct vertex{float x,y,z,u,v;};
static const GLuint expected[3]={0x0000ff,0x00ff00,0xff0000};
static const unsigned char red[4]={255,0,0,255},green[4]={0,255,0,255};
static bool pixel(int x,int y,GLuint rgb){unsigned char c[4]={};glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,c);return glGetError()==GL_NO_ERROR&&((GLuint)c[0]|(GLuint)c[1]<<8|(GLuint)c[2]<<16)==rgb;}
[[maybe_unused]] static bool cycle(unsigned i,unsigned w,unsigned h,unsigned colors){
 auto&r=duke_hd_dual_fixture;auto&c=r.row[i];c.width=w;c.height=h;c.before=port_xbox_gl1_free_pages();
 if(!ck(c.before>=5000&&!port_xbox_gl1_live()&&!duke_pbgl_context_retained()&&duke_pbkit_color_request(colors)))return false;
 pb_size((w==640?128u:256u)*1024u);
 if(!port_xbox_gl1_open((int)w,(int)h)){c.init_result=port_xbox_gl1_init_result();return ck(false);}
 c.init_result=port_xbox_gl1_init_result();c.opened=port_xbox_gl1_free_pages();
 VIDEO_MODE m=XVideoGetMode();c.bpp=m.bpp;c.refresh=m.refresh;
 port_xbox_gl1_buffer_t f={};if(!ck(port_xbox_gl1_backbuffer(&f)&&f.address&&f.width==w&&f.height==h&&m.width==(int)w&&m.height==(int)h&&m.bpp==32&&m.refresh==60))return false;
 c.pitch=f.pitch;c.colors=duke_pbkit_color_count();
 c.color_bytes=duke_pbkit_color_allocation_bytes();c.depth_bytes=duke_pbkit_depth_allocation_bytes();c.push_bytes=duke_pbkit_push_allocation_bytes();
 void*fb=XVideoGetFB();if(!ck(fb!=nullptr))return false;c.debug_bytes=(uint32_t)MmQueryAllocationSize(fb);
 const unsigned surface=w*h*4u;
 if(!ck(c.pitch==w*4u&&c.colors==colors&&c.color_bytes==surface*colors&&c.depth_bytes==surface&&c.debug_bytes==surface&&c.push_bytes==(w==640?139264u:270336u)&&c.opened<c.before))return false;
 const vertex v[]={{-32,-32,.5f,0,0},{32,-32,.5f,1,0},{32,32,.5f,1,1},{-32,-32,.5f,0,0},{32,32,.5f,1,1},{-32,32,.5f,0,1},{-64,-64,-.5f,0,0},{64,-64,-.5f,1,0},{64,64,-.5f,1,1},{-64,-64,-.5f,0,0},{64,64,-.5f,1,1},{-64,64,-.5f,0,1}};
 vertex *native=(vertex*)pbgl_alloc(sizeof(v));if(!ck(native!=nullptr))return false;memcpy(native,v,sizeof(v));
 GLuint tex[2]={};glGenTextures(2,tex);
 if(!ck(tex[0]&&tex[1]&&tex[0]!=tex[1]&&glGetError()==GL_NO_ERROR))return false;
 for(unsigned j=0;j<2;++j){glBindTexture(GL_TEXTURE_2D,tex[j]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,j?green:red);}
 glViewport(0,0,w,h);glMatrixMode(GL_PROJECTION);glLoadIdentity();
 glOrtho(-.5f*w,.5f*w,-.5f*h,.5f*h,-1.f,1.f);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);glClearDepth(1.0f);
 glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_TEXTURE_COORD_ARRAY);glVertexPointer(3,GL_FLOAT,sizeof(vertex),&native->x);glTexCoordPointer(2,GL_FLOAT,sizeof(vertex),&native->u);
 if(!ck(glGetError()==GL_NO_ERROR))return false;
 const unsigned cx=w/2,cy=h/2;uint64_t t=port_us();DWORD vb=pb_get_vbl_counter(),sent0=duke_pbkit_dual_state(1);uint32_t previous=0;
 for(unsigned k=0;k<12;++k){
  const uint32_t submitted=(uint32_t)(uintptr_t)pb_back_buffer()&0x03ffffffu;DWORD pvb=pb_get_vbl_counter();
  if(colors==2&&!ck(duke_pbkit_dual_state(0)==0&&duke_pbkit_dual_state(4)!=submitted))return false;
  const GLuint bg=k&1?0x00ffffu:expected[2];glClearColor(k&1?1.f:0.f,k&1?1.f:0.f,k&1?0.f:1.f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glBindTexture(GL_TEXTURE_2D,tex[0]);glDrawArrays(GL_TRIANGLES,0,6);glBindTexture(GL_TEXTURE_2D,tex[1]);glDrawArrays(GL_TRIANGLES,6,6);glFinish();
  if(!ck(glGetError()==GL_NO_ERROR&&pixel(cx,cy,expected[0])&&pixel(cx+24,cy+24,expected[0])&&pixel(cx-24,cy-24,expected[0])&&pixel(cx+48,cy,expected[1])&&pixel(cx,cy+48,expected[1])&&pixel(cx+80,cy,bg)&&pixel(cx,cy+80,bg)&&pixel(8,8,bg)&&pixel(w-9,h-9,bg)))return false;
  c.readbacks+=9;if(!ck(port_xbox_gl1_present(true)))return false;++c.presents;
  if(colors==2){
   c.sent=duke_pbkit_dual_state(1);c.queued=duke_pbkit_dual_state(2);c.retired=duke_pbkit_dual_state(3);
   if(!ck(duke_pbkit_dual_state(0)==0&&c.sent==sent0+k+1&&c.queued==c.sent&&c.retired==c.sent&&duke_pbkit_dual_state(4)==submitted&&((uint32_t)(uintptr_t)pb_back_buffer()&0x03ffffffu)!=submitted&&pb_get_vbl_counter()!=pvb))return false;
   if(k){if(!ck(pixel(8,8,previous)))return false;++c.prior_reads;}
  }
  previous=bg;
 }
 c.vbl_delta=pb_get_vbl_counter()-vb;c.time_us=(uint32_t)(port_us()-t);
 glDisableClientState(GL_TEXTURE_COORD_ARRAY);glDisableClientState(GL_VERTEX_ARRAY);glDisable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,0);glFinish();glDeleteTextures(2,tex);pbgl_free(native);glFinish();
 if(!ck(c.vbl_delta>0&&c.time_us>0&&glGetError()==GL_NO_ERROR&&!glIsTexture(tex[0])&&!glIsTexture(tex[1])&&port_xbox_gl1_dual_can_close()))return false;
 port_xbox_gl1_close();c.closed=port_xbox_gl1_free_pages();c.close_vbl=duke_pbkit_dual_state(6);c.close_dma=duke_pbkit_dual_state(7);
 if(!ck(!port_xbox_gl1_live()&&!duke_pbgl_context_retained()&&!duke_pbkit_color_allocation_bytes()&&!duke_pbkit_depth_allocation_bytes()&&c.closed>c.opened))return false;
 if(colors==2&&!ck(c.close_vbl==1&&c.close_dma==1&&c.prior_reads==11))return false;
 ++r.cycles;return true;
}
[[maybe_unused]] static int32_t cost(const volatile row_t&c){return (int32_t)c.before-(int32_t)c.opened;}
[[maybe_unused]] static bool near(int32_t a,int32_t b){return a>=b-1&&a<=b+1;}
[[maybe_unused]] static bool negative(){
 auto&r=duke_hd_dual_fixture;r.negative=1;
 if(!ck(duke_pbkit_color_request(2)))return false;pb_size(256u*1024u);
 if(!ck(port_xbox_gl1_open(1280,720)))return false;
 GLuint id=0;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,red);
 glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glFinish();
 if(!ck(glGetError()==GL_NO_ERROR&&glIsTexture(id)))return false;
 r.neg_before=port_xbox_gl1_free_pages();const uint32_t sent=duke_pbkit_dual_state(1);
 if(!ck(pb_finished()==1&&duke_pbkit_dual_state(1)==sent+1&&!port_xbox_gl1_dual_can_close()))return false;
 port_xbox_gl1_close();
 if(!ck(!port_xbox_gl1_open(1280,720)&&port_xbox_gl1_live()&&duke_pbgl_context_retained()))return false;
 r.neg_after=port_xbox_gl1_free_pages();r.neg_phase=duke_pbkit_dual_state(0);r.neg_sent=duke_pbkit_dual_state(1);r.neg_context=duke_pbgl_context_retained();r.neg_live=port_xbox_gl1_live();
 r.neg_color=duke_pbkit_color_allocation_bytes();r.neg_depth=duke_pbkit_depth_allocation_bytes();r.neg_push=duke_pbkit_push_allocation_bytes();r.neg_texture=glIsTexture(id);
 return ck(r.neg_after==r.neg_before&&r.neg_phase>=1&&r.neg_phase<=3&&r.neg_sent==sent+1&&r.neg_context&&r.neg_live&&r.neg_color==7372800u&&r.neg_depth==3686400u&&r.neg_push==270336u&&r.neg_texture);
}
int main(){auto&r=duke_hd_dual_fixture;bool ok=ck(port_xbox_system_start());if(ok){
 r.encoder=XVideoGetEncoderSettings();void*cursor=nullptr;port_xbox_gl1_mode_t mode;
 while(port_xbox_gl1_mode_next(&mode,&cursor)){++r.modes;r.has480|=(mode.width==640&&mode.height==480&&mode.refresh==60);r.has720|=(mode.width==1280&&mode.height==720&&mode.refresh==60);}
 const unsigned standard=r.encoder&VIDEO_STANDARD_MASK;
 ok=ck((r.encoder&VIDEO_ADAPTER_MASK)==4u&&(standard==0x100u||standard==0x200u)&&(r.encoder&VIDEO_MODE_720P)&&r.has480&&r.has720);
 }
 #if defined(DUKE_HD_DUAL_NEGATIVE) && DUKE_HD_DUAL_NEGATIVE
 if(ok)ok=negative();
#else
 if(ok)ok=cycle(0,640,480,2)&&cycle(1,1280,720,3)&&cycle(2,1280,720,3)&&cycle(3,1280,720,2)&&cycle(4,1280,720,3)&&cycle(5,640,480,2);
 if(ok)ok=ck(r.cycles==6&&r.row[2].color_bytes-r.row[3].color_bytes==900u*4096u&&
    r.row[4].color_bytes-r.row[3].color_bytes==900u*4096u&&near(cost(r.row[2])-cost(r.row[3]),900)&&near(cost(r.row[4])-cost(r.row[3]),900)&&near(cost(r.row[2]),cost(r.row[4]))&&
    near((int32_t)r.row[2].closed,(int32_t)r.row[2].before)&&near((int32_t)r.row[3].closed,(int32_t)r.row[3].before)&&near((int32_t)r.row[4].closed,(int32_t)r.row[4].before));
#endif
 r.status=ok?1u:2u;__atomic_store_n(&r.sequence,2u,__ATOMIC_RELEASE);for(;;)Sleep(1000);
}
