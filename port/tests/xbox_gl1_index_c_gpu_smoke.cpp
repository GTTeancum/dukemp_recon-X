// Detached legal public PBGL range-owner parity. No game assets, no UV state.
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <pbgl.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"
extern "C" void duke_pbgl_draw_elements16_range(GLenum,GLsizei,const void*,GLuint,GLuint);
struct receipt_t {
 uint32_t magic[4],version,size,seq,status,checks,hold,arm,draws,pairs,reads,invalid,
    immutable,x87_ok,bytes,before,allocated,freed,presents,closed,error;
 uint32_t rgb[8][3];
};
static_assert(sizeof(receipt_t)==192,"receipt ABI");
#ifndef DUKE_INDEX_C_ARM
#error "explicit fixture arm required"
#endif
extern "C" {alignas(16) volatile receipt_t duke_index_c_gpu={
 {0x454b5544,0x47504349,0x314c4758,0x54504352},1,sizeof(receipt_t),0,0,0,0,DUKE_INDEX_C_ARM};}
static volatile receipt_t&r=duke_index_c_gpu;
static bool ck(bool ok){if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;}
static bool gl_ok(){r.error=glGetError();return ck(!r.error);}
struct vertex_t {float x,y,z;unsigned char rgba[4];};
static_assert(sizeof(vertex_t)==16,"vertex layout");
static vertex_t vertices[9];
static void vertex(unsigned i,float x,float y,unsigned char red,unsigned char green,unsigned char blue){
 vertices[i]={x,y,0,{red,green,blue,255}};
}
static void tri(unsigned offset,float x,unsigned char red,unsigned char green,unsigned char blue){
 vertex(offset,x-100,100,red,green,blue);
 vertex(offset+1,x+100,100,red,green,blue);
 vertex(offset+2,x,380,red,green,blue);
}
static void clear(){glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
static bool read_row(unsigned row,const uint32_t*expected){
 const int xs[]={180,460,320};
 glFinish();if(!gl_ok())return false;
 for(unsigned j=0;j<3;++j){
  unsigned char p[4]={};
  glReadPixels(xs[j],180,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
  const uint32_t actual=(uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);
  r.rgb[row][j]=actual;
  if(!gl_ok()||!ck(actual==expected[j]))return false;
  ++r.reads;
 }
 return true;
}
static bool x87(){
 float v=0;__asm__ volatile("fld1; fld1; faddp; fstps %0":"=m"(v)::"st","memory");
 if(!ck(v==2.f))return false;++r.x87_ok;return true;
}
static bool pair(unsigned row,unsigned first,unsigned count,bool swap){
 // Every count is a positive multiple of 3, including odd lists.
 GLushort local[243],source[243],saved[243];
 unsigned a=swap?6u:0u,b=swap?0u:6u;
 for(unsigned j=0;j<count;j+=3){local[j]=(GLushort)a;local[j+1]=(GLushort)(a+1);local[j+2]=(GLushort)(a+2);}
 local[count-6]=(GLushort)b;local[count-5]=(GLushort)(b+1);local[count-4]=(GLushort)(b+2);
 local[count-3]=3;local[count-2]=4;local[count-1]=5;
 for(unsigned j=0;j<count;++j)source[j]=(GLushort)(first+local[j]);
 memcpy(saved,source,count*sizeof(GLushort));
 uint32_t expected[]={swap?0x0000ffu:0xff0000u,0x00ff00u,0};
 if(row==0){
  clear();duke_pbgl_draw_elements16_range(GL_TRIANGLES,(GLsizei)count,source,first+1,8);
  if(!ck(glGetError()==GL_INVALID_VALUE&&glGetError()==GL_NO_ERROR))return false;++r.invalid;
  duke_pbgl_draw_elements16_range(GL_TRIANGLES,(GLsizei)count,source,first,8);
  if(!ck(glGetError()==GL_INVALID_VALUE&&glGetError()==GL_NO_ERROR))return false;++r.invalid;
  if(!ck(!memcmp(saved,source,count*sizeof(GLushort))))return false;++r.immutable;
 }
 clear();glDrawElements(GL_TRIANGLES,(GLsizei)count,GL_UNSIGNED_SHORT,local);++r.draws;
 if(!gl_ok()||!read_row(2*row,expected))return false;
 clear();duke_pbgl_draw_elements16_range(GL_TRIANGLES,(GLsizei)count,source,first,9);++r.draws;
 if(!gl_ok()||!x87()||!read_row(2*row+1,expected))return false;
 if(!ck(!memcmp(saved,source,count*sizeof(GLushort))))return false;++r.immutable;
 if(!ck(port_xbox_gl1_present(true))||!gl_ok())return false;++r.presents;++r.pairs;
 return true;
}
static bool run(){
 if(!ck(port_xbox_system_start())||!ck(port_xbox_gl1_open(640,480)))return false;
 tri(0,180,255,0,0);tri(3,460,0,255,0);tri(6,180,0,0,255);
 r.bytes=sizeof(vertices);r.before=port_xbox_gl1_free_pages();
 auto *native=(vertex_t*)pbgl_alloc(sizeof(vertices));
 if(!ck(native!=nullptr))return false;
 memcpy(native,vertices,sizeof(vertices));r.allocated=port_xbox_gl1_free_pages();
 if(!ck(r.before-r.allocated==1))return false;
 glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
 glDisable(GL_BLEND);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glClearColor(0,0,0,1);
 // Exactly one legal enable of each regular array; never call texture-coordinate state.
 glVertexPointer(3,GL_FLOAT,sizeof(vertex_t),&native[0].x);
 glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(vertex_t),native[0].rgba);
 glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_COLOR_ARRAY);
 if(!gl_ok())return false;
 if(!pair(0,4096,243,false)||!pair(1,65527,33,true)||!pair(2,17,30,false)||!pair(3,0,48,true))return false;
 if(!ck(!memcmp(native,vertices,sizeof(vertices))))return false;++r.immutable;
 glFinish();if(!gl_ok())return false;
 glDisableClientState(GL_COLOR_ARRAY);glDisableClientState(GL_VERTEX_ARRAY);if(!gl_ok())return false;
 pbgl_free(native);r.freed=port_xbox_gl1_free_pages();if(!ck(r.freed==r.before))return false;
 port_xbox_gl1_close();r.closed=!port_xbox_gl1_live();return ck(r.closed!=0);
}
int main(){bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
