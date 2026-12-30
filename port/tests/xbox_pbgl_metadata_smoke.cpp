// Standalone synthetic PBGL metadata lifetime, no game/media.
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <GL/gl.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/glext.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"
extern "C" {
uint32_t duke_pbgl_metadata_select(uint32_t);
uint32_t duke_pbgl_metadata_bound(uint32_t);
uint32_t duke_pbgl_metadata_requested(void);
uint32_t duke_pbgl_metadata_growths(void);
uint32_t duke_pbgl_metadata_moves(void);
unsigned int pbgl_tex_get_cap(void);
unsigned int pbgl_tex_get_num(void);
}
struct mode_t {uint32_t nominal,before,opened,requested,closed;};
struct growth_t {uint32_t capacity,count,requested,grows,moves,bound[4],bytes_checked;};
struct receipt_t {
 uint32_t magic[4],version,size,sequence,status,checks,hold,baseline,cycles;
 mode_t mode[5];growth_t growth[2];
 uint32_t names_checked,pixel_bytes_checked,readback_errors,final_moves,old_units_valid,final_free;
};
static_assert(sizeof(receipt_t)==252,"metadata fixture receipt");
extern "C" {
alignas(16) volatile receipt_t duke_pbgl_metadata_smoke={
 {0x454b5544,0x4154454d,0x314c4758,0x54504352},1,sizeof(receipt_t),0,0,0,0
};
}
static bool check(bool ok) {
 auto&r=duke_pbgl_metadata_smoke;if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;
}
static const unsigned char colors[4][16]={
 {255,0,0,255,255,0,0,255,255,0,0,255,255,0,0,255},
 {0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255},
 {0,0,255,255,0,0,255,255,0,0,255,255,0,0,255,255},
 {255,255,0,255,255,255,0,255,255,255,0,255,255,255,0,255}
};
static bool pixels(const GLuint *ids) {
 auto &r=duke_pbgl_metadata_smoke;
 for(unsigned u=0;u<4;++u){
  uint32_t actual=duke_pbgl_metadata_bound(u);
  if(!check(actual==ids[u]))return false; // Never dereference unowned/stale metadata.
  glActiveTexture(GL_TEXTURE0+u);
  unsigned char got[16]={};glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,got);
  if(glGetError()!=GL_NO_ERROR||memcmp(got,colors[u],sizeof(got))){++r.readback_errors;return check(false);}
  r.pixel_bytes_checked+=sizeof(got);
 }
 return true;
}
static bool init_mode(unsigned row,uint32_t capacity,GLuint *ids) {
 auto &r=duke_pbgl_metadata_smoke;auto &m=r.mode[row];m.nominal=capacity;
 if(!check(duke_pbgl_metadata_select(capacity)==1))return false;
 m.before=port_xbox_gl1_free_pages();
 if(!check(port_xbox_gl1_open(640,480)))return false;
 m.opened=port_xbox_gl1_free_pages();m.requested=duke_pbgl_metadata_requested();
 if(!check(pbgl_tex_get_cap()==capacity&&pbgl_tex_get_num()==1&&m.requested==capacity*388u))return false;
 glGenTextures(4,ids);
 if(!check(glGetError()==GL_NO_ERROR&&ids[0]==1&&ids[1]==2&&ids[2]==3&&ids[3]==4))return false;
 for(unsigned u=0;u<4;++u){
  glActiveTexture(GL_TEXTURE0+u);glBindTexture(GL_TEXTURE_2D,ids[u]);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,colors[u]);
  if(!check(glGetError()==GL_NO_ERROR&&glIsTexture(ids[u])))return false;
 }
 return pixels(ids);
}
static bool end_mode(unsigned row,GLuint *ids,GLuint n){
 auto&r=duke_pbgl_metadata_smoke;
 for(unsigned u=0;u<4;++u){glActiveTexture(GL_TEXTURE0+u);glBindTexture(GL_TEXTURE_2D,0);}
 glFinish();glDeleteTextures(n,ids);
 if(!check(glGetError()==GL_NO_ERROR&&pbgl_tex_get_num()==1))return false;
 for(unsigned i=0;i<n;++i)if(!check(!glIsTexture(ids[i])))return false;
 port_xbox_gl1_close();r.mode[row].closed=port_xbox_gl1_free_pages();
 if(!check(!port_xbox_gl1_live()&&!duke_pbgl_metadata_requested()&&!pbgl_tex_get_cap()))return false;
 ++r.cycles;return true;
}
static bool growth(unsigned row) {
 auto&r=duke_pbgl_metadata_smoke;GLuint ids[284]={};
 if(!init_mode(row,64,ids))return false;
 void *block=malloc(65536);
 if(!check(block!=nullptr))return false;
 // Ordinary independent heap ownership to encourage (not force) a real move.
 volatile unsigned char *guard=(volatile unsigned char*)block;guard[0]=0x5a;guard[65535]=0xa5;
 const unsigned count[2]={80,200};unsigned total=4;
 for(unsigned k=0;k<2;++k){
  auto&g=r.growth[k];
  glGenTextures(count[k],ids+total);total+=count[k];
  g.capacity=pbgl_tex_get_cap();g.count=pbgl_tex_get_num();g.requested=duke_pbgl_metadata_requested();
  g.grows=duke_pbgl_metadata_growths();g.moves=duke_pbgl_metadata_moves();
  r.final_moves=g.moves;
  if(!check(glGetError()==GL_NO_ERROR&&g.count==total+1&&g.capacity==(k?344u:144u)&&
      g.requested==g.capacity*388u&&g.grows==k+1))return false;
  bool all=true;
  for(unsigned u=0;u<4;++u){
   g.bound[u]=duke_pbgl_metadata_bound(u);
   if(g.bound[u]!=ids[u])all=false;
  }
  r.old_units_valid=all;
  // Baseline intentionally stops after a demonstrated native relocation
  // with stale CPU unit pointers. No stale pointer dereference, no cleanup
  // that could use it; this isolated fixture is not a production pass.
  if(!all)return check(false);
  for(unsigned j=0;j<total;++j){
   if(!check(ids[j]==j+1&&glIsTexture(ids[j])))return false;
   ++r.names_checked;
  }
  uint32_t old=r.pixel_bytes_checked;
  if(!pixels(ids))return false;
  g.bytes_checked=r.pixel_bytes_checked-old;
 }
 if(!check(guard[0]==0x5a&&guard[65535]==0xa5))return false;
 free(block);
 if(!check(r.final_moves>0&&r.old_units_valid&&r.growth[0].bytes_checked==64&&r.growth[1].bytes_checked==64))return false;
 return end_mode(row,ids,total);
}
int main(){
 auto&r=duke_pbgl_metadata_smoke;r.status=3;
 bool ok=check(port_xbox_system_start());
#ifdef DUKEMP_METADATA_BASELINE
 r.baseline=1;
 if(ok)ok=growth(0);
#else
 const unsigned sizes[4]={256,256,64,256};
 for(unsigned i=0;i<4&&ok;++i){GLuint ids[4]={};ok=init_mode(i,sizes[i],ids)&&end_mode(i,ids,4);}
 if(ok)ok=growth(4);
 if(ok)ok=check(r.cycles==5&&r.mode[1].requested==99328&&r.mode[2].requested==24832&&
  r.mode[3].requested==99328&&r.names_checked==368&&r.pixel_bytes_checked==448&&!r.readback_errors);
#endif
 r.final_free=port_xbox_gl1_free_pages();r.status=ok?1:2;
 __atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);
 for(;;)Sleep(1000);
}
