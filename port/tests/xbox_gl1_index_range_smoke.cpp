// Detached ordinary indexed-range qualification; no retail input.
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include "xbox_pbgl_compat.h"
#include "xbox_gl1_resource_receipt.h"
#include "xbox_pbgl_display.h"
#include "xbox_system.h"
#include "xbox_gl1_index_span.h"
extern "C" void duke_pbgl_draw_elements16_range(GLenum,GLsizei,const void*,GLuint,GLuint);
extern "C" uint32_t duke_gl1_stage_fixture_bytes(void);
extern "C" uint32_t duke_gl1_stage_fixture_retire(void);
extern "C" int duke_gl1_index_fixture_match(uint32_t,const void*,uint32_t);
struct receipt_t {
 uint32_t magic[4],version,size,seq,status,checks,hold,enabled;
 uint32_t before,after,logical,physical,freed,after_release;
 uint32_t invalid,span_checks,attribute_checks,attribute_bytes,colors[9],draws,presents,closed;
 uint32_t before_strip,after_strip,strip_logical,strip_physical,strip_freed;
 uint32_t basezero_logical,basezero_physical,basezero_freed,source_same;
};
static_assert(sizeof(receipt_t)==168,"index range fixture receipt ABI");
extern "C" {alignas(16) volatile receipt_t duke_gl1_index_range_fixture={
 {0x454b5544,0x58444e49,0x314c4758,0x54504352},1,sizeof(receipt_t),0,0,0,0,
#if defined(DUKEMP_XBOX_GL1_INDEX_RANGE)
 1
#else
 0
#endif
};}
static volatile receipt_t&r=duke_gl1_index_range_fixture;
static bool req(bool ok){if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;}
struct vertex_t {float xyz[3],normal[3];unsigned char color[4];float uv[4][2];uint32_t guard;};
static_assert(sizeof(vertex_t)==64,"source stride");
enum {FIRST=4096,LAST=4104,N=LAST+1,COUNT=243};
static vertex_t verts[N];
static GLushort idx[COUNT];
static const unsigned offsets[7]={offsetof(vertex_t,xyz),offsetof(vertex_t,normal),offsetof(vertex_t,color),offsetof(vertex_t,uv),offsetof(vertex_t,uv)+8,offsetof(vertex_t,uv)+16,offsetof(vertex_t,uv)+24};
static const unsigned widths[7]={12,12,4,8,8,8,8};
static uint32_t fnv(const void*p,unsigned n){uint32_t x=2166136261u;const unsigned char*b=(const unsigned char*)p;while(n--)x=(x^*b++)*16777619u;return x;}
static void position(unsigned i,float x,float y,unsigned rgb){auto&v=verts[i];v.xyz[0]=x;v.xyz[1]=y;v.xyz[2]=0;v.color[0]=(unsigned char)rgb;v.color[1]=(unsigned char)(rgb>>8);v.color[2]=(unsigned char)(rgb>>16);v.color[3]=255;}
static void tri(unsigned base,float x,unsigned rgb){position(base,x-100,100,rgb);position(base+1,x+100,100,rgb);position(base+2,x,380,rgb);}
static uint32_t read(int x,int y){unsigned char p[4]={};port_xbox_gl1_read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16;}
static bool pixel(unsigned at,int x,int y,uint32_t expect){r.colors[at]=read(x,y);return req(r.colors[at]==expect);}
static void clear(){glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
static bool compare_stage(unsigned first,unsigned count){
 unsigned at=0;
 for(unsigned a=0;a<7;++a){
  for(unsigned j=0;j<count;++j){
   const unsigned char*p=(const unsigned char*)&verts[first+j]+offsets[a];
   if(!req(duke_gl1_index_fixture_match(at+j*widths[a],p,widths[a])!=0))return false;
   ++r.attribute_checks;r.attribute_bytes+=widths[a];
  }
  at+=(count*widths[a]+15u)&~15u;
 }
 return req(duke_xbox_resource_receipt.staging_live==at);
}
static bool bad(GLenum mode,GLsizei n,const void*p,GLuint first,GLuint size,GLenum err) {
 duke_pbgl_draw_elements16_range(mode,n,p,first,size);
 if(!req(glGetError()==err&&glGetError()==GL_NO_ERROR))return false;
 ++r.invalid;return true;
}
static bool guards(){
 const GLushort in[3]={FIRST,FIRST+1,FIRST+2};
 duke_gl1_index_span_t z={17,19};
 if(!req(!duke_gl1_index_span(nullptr,3,&z)&&z.first==17&&z.count==19))return false;
 if(!req(!duke_gl1_index_span(in,0,&z)&&z.first==17&&z.count==19))return false;
 if(!req(!duke_gl1_index_span(in,262145,&z)&&z.first==17&&z.count==19))return false;
 if(!req(!duke_gl1_index_span(in,3,nullptr)))return false;
 if(!req(duke_gl1_index_span(in,3,&z)&&z.first==FIRST&&z.count==3))return false;
 const unsigned char odd[7]={0x5a,0xff,0xff,0,0,0x21,0x43};
 if(!req(duke_gl1_index_span(odd+1,3,&z)&&z.first==0&&z.count==65536u))return false;
 r.span_checks=6;
 if(!bad(0xA,3,in,FIRST,3,GL_INVALID_ENUM)||
    !bad(GL_TRIANGLES,0,in,FIRST,3,GL_INVALID_VALUE)||
    !bad(GL_TRIANGLES,-1,in,FIRST,3,GL_INVALID_VALUE)||
    !bad(GL_TRIANGLES,262145,in,FIRST,3,GL_INVALID_VALUE)||
    !bad(GL_TRIANGLES,3,nullptr,FIRST,3,GL_INVALID_VALUE)||
    !bad(GL_TRIANGLES,3,in,FIRST-1,4,GL_INVALID_VALUE)||
    !bad(GL_TRIANGLES,3,in,FIRST+1,2,GL_INVALID_VALUE)||
    !bad(GL_TRIANGLES,3,in,FIRST,2,GL_INVALID_VALUE)||
    !bad(GL_TRIANGLES,3,in,FIRST,4,GL_INVALID_VALUE)||
    !bad(GL_TRIANGLES,3,in,FIRST,0,GL_INVALID_VALUE)||
    !bad(GL_TRIANGLES,3,in,65536,65536,GL_INVALID_VALUE))return false;
 glBegin(GL_TRIANGLES);
 duke_pbgl_draw_elements16_range(GL_TRIANGLES,3,in,FIRST,3);
 glEnd();
 if(!req(glGetError()==GL_INVALID_OPERATION&&glGetError()==GL_NO_ERROR))return false;
 ++r.invalid;return true;
}
static bool run(){
 if(!req(port_xbox_system_start()&&port_xbox_gl1_open(640,480)))return false;
 port_xbox_gl1_reset_clients();
 glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_LIGHTING);
 for(unsigned u=0;u<4;++u){port_xbox_gl1_active(GL_TEXTURE0+u);glDisable(GL_TEXTURE_2D);}
 port_xbox_gl1_active(GL_TEXTURE0);
 if(!req(glGetError()==GL_NO_ERROR)||!guards())return false;
 for(unsigned i=0;i<N;++i){
  position(i,-1000,-1000,0xffffffu);
  verts[i].normal[0]=(float)(i%7);verts[i].normal[1]=(float)(i%11);verts[i].normal[2]=(float)(i%13);
  for(unsigned u=0;u<4;++u){verts[i].uv[u][0]=(float)((i+u*3)%19)*0.0625f;verts[i].uv[u][1]=(float)((i+u*7)%17)*0.03125f;}
  verts[i].guard=0xba980000u+i;
 }
 tri(FIRST,180,0x0000ffu);tri(FIRST+3,460,0x00ff00u);tri(FIRST+6,180,0xff0000u);
 for(unsigned k=0;k<COUNT;k+=3){idx[k]=FIRST;idx[k+1]=FIRST+1;idx[k+2]=FIRST+2;}
 idx[COUNT-6]=FIRST+6;idx[COUNT-5]=FIRST+7;idx[COUNT-4]=FIRST+8;
 idx[COUNT-3]=FIRST+3;idx[COUNT-2]=FIRST+4;idx[COUNT-1]=FIRST+5;
 port_xbox_gl1_vertex(3,GL_FLOAT,sizeof(vertex_t),verts[0].xyz);port_xbox_gl1_enable_client(GL_VERTEX_ARRAY);
 port_xbox_gl1_normal(GL_FLOAT,sizeof(vertex_t),verts[0].normal);port_xbox_gl1_enable_client(GL_NORMAL_ARRAY);
 port_xbox_gl1_color(4,GL_UNSIGNED_BYTE,sizeof(vertex_t),verts[0].color);port_xbox_gl1_enable_client(GL_COLOR_ARRAY);
 for(unsigned u=0;u<4;++u){port_xbox_gl1_client_active(GL_TEXTURE0+u);port_xbox_gl1_texcoord(2,GL_FLOAT,sizeof(vertex_t),verts[0].uv[u]);port_xbox_gl1_enable_client(GL_TEXTURE_COORD_ARRAY);}
 port_xbox_gl1_client_active(GL_TEXTURE2);
 const uint32_t vh=fnv(verts,sizeof(verts)),ih=fnv(idx,sizeof(idx));
 clear();r.before=port_xbox_gl1_free_pages();
 port_xbox_gl1_elements(GL_TRIANGLES,COUNT,GL_UNSIGNED_SHORT,idx);++r.draws;
 r.logical=duke_xbox_resource_receipt.staging_live;r.physical=duke_gl1_stage_fixture_bytes();r.after=port_xbox_gl1_free_pages();
 const unsigned first=r.enabled?FIRST:0,count=r.enabled?9:N;
 if(!req(r.logical==(r.enabled?592u:246352u)&&r.physical==(r.enabled?4096u:249856u)&&r.before-r.after==r.physical/4096u))return false;
 if(!compare_stage(first,count)||!pixel(0,180,180,0xff0000u)||!pixel(1,460,180,0x00ff00u)||!pixel(2,320,180,0))return false;
 if(!req(fnv(verts,sizeof(verts))==vh&&fnv(idx,sizeof(idx))==ih))return false;
 r.source_same=1;
 if(!req(port_xbox_gl1_present(true)))return false;++r.presents;
 r.freed=duke_gl1_stage_fixture_retire();r.after_release=port_xbox_gl1_free_pages();
 if(!req(r.freed==r.physical&&r.after_release-r.after==r.physical/4096u&&!duke_gl1_stage_fixture_bytes()))return false;
 position(FIRST,80,100,0x00ffffu);position(FIRST+1,280,100,0x00ffffu);position(FIRST+2,80,380,0x00ffffu);position(FIRST+3,280,380,0x00ffffu);
 const GLushort strip[4]={FIRST,FIRST+1,FIRST+2,FIRST+3};
 clear();r.before_strip=port_xbox_gl1_free_pages();
 port_xbox_gl1_elements(GL_TRIANGLE_STRIP,4,GL_UNSIGNED_SHORT,strip);++r.draws;
 r.after_strip=port_xbox_gl1_free_pages();r.strip_logical=duke_xbox_resource_receipt.staging_live;r.strip_physical=duke_gl1_stage_fixture_bytes();
 if(!compare_stage(r.enabled?FIRST:0,r.enabled?4:4100)||!req(r.before_strip-r.after_strip==r.strip_physical/4096u)||
    !pixel(3,120,150,0x00ffffu)||!pixel(4,240,330,0x00ffffu)||!pixel(5,460,180,0))return false;
 if(!req(port_xbox_gl1_present(true)))return false;++r.presents;
 r.strip_freed=duke_gl1_stage_fixture_retire();
 if(!req(r.strip_freed==r.strip_physical&&!duke_gl1_stage_fixture_bytes()&&port_xbox_gl1_free_pages()==r.before_strip))return false;
 tri(0,460,0xffff00u);const GLushort zero[3]={0,1,2};
 clear();port_xbox_gl1_elements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,zero);++r.draws;
 r.basezero_logical=duke_xbox_resource_receipt.staging_live;r.basezero_physical=duke_gl1_stage_fixture_bytes();
 if(!compare_stage(0,3)||!req(r.basezero_logical==240u&&r.basezero_physical==4096u)||
    !pixel(6,460,180,0xffff00u)||!pixel(7,180,180,0)||!pixel(8,320,180,0))return false;
 if(!req(port_xbox_gl1_present(true)))return false;++r.presents;
 r.basezero_freed=duke_gl1_stage_fixture_retire();
 if(!req(r.basezero_freed==4096&&!duke_gl1_stage_fixture_bytes()&&glGetError()==GL_NO_ERROR))return false;
 port_xbox_gl1_release_clients();port_xbox_gl1_close();r.closed=!port_xbox_gl1_live();return req(r.closed==1);
}
int main(){r.status=3;bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
