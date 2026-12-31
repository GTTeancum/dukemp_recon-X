// Detached native UV staging alias qualification; synthetic geometry/textures only.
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
#if !defined(DUKEMP_XBOX_GL1_INDEX_RANGE)
#error "both fixture arms must use the same checked indexed-range owner"
#endif
extern "C" uint32_t duke_gl1_stage_fixture_bytes(void);
extern "C" uint32_t duke_gl1_stage_fixture_retire(void);
extern "C" int duke_gl1_index_fixture_match(uint32_t,const void*,uint32_t);
extern "C" uint32_t duke_pbgl_owner_physical(unsigned);
extern "C" uint32_t duke_pbgl_owner_absent(unsigned);

enum {FIRST=1024,LAST=1536,SPAN=LAST-FIRST+1,CASES=12,CYCLES=2,PIXELS=6};
struct row_t {
 uint32_t units,variant,unique_uv,expected_logical,logical,physical,before,after,
          retired,released,client_unit,server_unit,attribute_checks,attribute_bytes,
          rgb[PIXELS],expected[PIXELS],source_same,complete;
};
struct cycle_t {
 uint32_t before,opened,after_textures,before_delete,after_delete,closed,close_ok;
 row_t rows[CASES];
};
struct receipt_t {
 uint32_t magic[4],version,size,sequence,status,checks,hold,enabled,
          cycles,draws,presents,pixels,matrix_checks,texture_reads,texture_bytes,
          source_checks,stage_checks,stage_bytes;
 cycle_t cycle[CYCLES];
};
static_assert(sizeof(row_t)==112,"UV case ABI");
static_assert(sizeof(cycle_t)==1372,"UV cycle ABI");
static_assert(sizeof(receipt_t)==2828,"UV fixture ABI");
extern "C" {alignas(16) volatile receipt_t duke_gl1_uv_gpu_fixture={
 {0x454b5544,0x47565558,0x314c4758,0x54504352},1,sizeof(receipt_t),0,0,0,0,
#if defined(DUKEMP_XBOX_STAGE_UV_DEDUP)
 1
#else
 0
#endif
};}
static volatile receipt_t&r=duke_gl1_uv_gpu_fixture;
static bool req(bool ok){if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;}

struct spec_t {unsigned units,kind[4];};
static const spec_t spec[CASES]={
 {2,{0,0,0,0}},{2,{0,1,0,0}},{2,{0,2,0,0}},
 {3,{0,0,0,0}},{3,{0,0,1,0}},{3,{0,0,2,0}},
 {4,{0,0,0,0}},{4,{0,0,0,1}},{4,{0,0,0,2}},
 {4,{0,1,2,0}},{4,{0,1,2,3}},{4,{0,1,0,1}}
};
static const unsigned shift[4]={0,1,7,2};
static const uint32_t color[4]={0x0000ffu,0x00ff00u,0xff0000u,0x00ffffu};
static const unsigned base[5]={1024,1152,1280,1408,1532};
static const unsigned center[5]={64,192,320,448,576};
static float positions[LAST+1][3],uv[2*LAST+2][2],separate_uv[LAST+1][2];
static GLushort indices[15];
static unsigned char texture_bytes[4][8*8*4],read_texture[8*8*4];

static uint32_t fnv(const void*p,size_t n,uint32_t h=2166136261u){
 const unsigned char*q=(const unsigned char*)p;while(n--)h=(h^*q++)*16777619u;return h;
}
static uint32_t source_hash(){
 uint32_t h=fnv(positions,sizeof(positions));h=fnv(uv,sizeof(uv),h);
 h=fnv(separate_uv,sizeof(separate_uv),h);h=fnv(indices,sizeof(indices),h);
 return fnv(texture_bytes,sizeof(texture_bytes),h);
}
static void coord(float (&p)[2],unsigned k,unsigned offset){
 p[0]=((float)((k+offset)&7u)+0.5f)/8.0f;p[1]=0.5f;
}
static void setup_source(){
 for(unsigned i=0;i<=LAST;++i){positions[i][0]=-1024;positions[i][1]=-1024;positions[i][2]=0;coord(separate_uv[i],i,2);}
 for(unsigned i=0;i<2*LAST+2u;++i)coord(uv[i],i,0);
 for(unsigned k=0;k<5;++k)for(unsigned j=0;j<3;++j){
  const unsigned i=base[k]+2u*j;
  positions[i][0]=(float)center[k]+(j==0?-48.0f:j==1?48.0f:0.0f);
  positions[i][1]=j==2?380.0f:100.0f;
  coord(uv[i],k,0);coord(uv[i+1],k,1);coord(uv[2*i],k,7);coord(separate_uv[i],k,2);
  indices[3*k+j]=(GLushort)i;
 }
 for(unsigned u=0;u<4;++u)for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x){
  // The actual independent unit matrix translates by (u+1)/8. A shared
  // original coord at stripe k therefore hits the lit texel only at k=u.
  const uint32_t c=x==2*u+1?color[u]:0;
  unsigned char*p=texture_bytes[u]+(y*8+x)*4;
  p[0]=(unsigned char)c;p[1]=(unsigned char)(c>>8);p[2]=(unsigned char)(c>>16);p[3]=255;
 }
}
static const float* view(unsigned kind){return kind==1?uv[1]:kind==3?separate_uv[0]:uv[0];}
static unsigned stride(unsigned kind){return kind==2?16u:8u;}
static void matrix_for(unsigned u,float (&m)[16]){
 memset(m,0,sizeof(m));m[0]=m[5]=m[10]=m[15]=1.0f;m[12]=(float)(u+1)*0.125f;
}
static bool matrices(){
 for(unsigned u=0;u<4;++u){
  port_xbox_gl1_active(GL_TEXTURE0+u);float m[16],got[16];matrix_for(u,m);
  glGetFloatv(GL_TEXTURE_MATRIX,got);
  if(!req(glGetError()==GL_NO_ERROR&&!memcmp(m,got,sizeof(m))))return false;
  ++r.matrix_checks;
 }
 return true;
}
static bool readback_texture(unsigned u,const GLuint ids[4]){
 port_xbox_gl1_active(GL_TEXTURE0+u);port_xbox_gl1_bind(GL_TEXTURE_2D,ids[u]);
 glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,read_texture);
 if(!req(glGetError()==GL_NO_ERROR&&!memcmp(read_texture,texture_bytes[u],sizeof(read_texture))))return false;
 ++r.texture_reads;r.texture_bytes+=sizeof(read_texture);return true;
}
static unsigned aligned(unsigned elements,unsigned bytes){return (elements*bytes+15u)&~15u;}
static bool check_stage(unsigned c,volatile row_t &out){
 const auto&s=spec[c];unsigned at=0,off[4]={},unique=0;
 for(unsigned j=0;j<SPAN;++j){
  if(!req(duke_gl1_index_fixture_match(at+j*12,positions[FIRST+j],12)!=0))return false;
  ++out.attribute_checks;out.attribute_bytes+=12;
 }
 at+=aligned(SPAN,12);
 // Independent integer-class oracle: only the two exact addresses/stride
 // represented by the same kind may share a region.
 for(unsigned u=0;u<s.units;++u){
  unsigned prior=u;
  if(r.enabled)for(unsigned v=0;v<u;++v)if(s.kind[v]==s.kind[u]){prior=v;break;}
  if(prior==u){off[u]=at;at+=aligned(SPAN,8);++unique;}else off[u]=off[prior];
  for(unsigned j=0;j<SPAN;++j){
   const unsigned i=FIRST+j;
   const float *want=s.kind[u]==1?uv[i+1]:s.kind[u]==2?uv[2*i]:s.kind[u]==3?separate_uv[i]:uv[i];
   if(!req(duke_gl1_index_fixture_match(off[u]+j*8,want,8)!=0))return false;
   ++out.attribute_checks;out.attribute_bytes+=8;
  }
 }
 out.unique_uv=unique;out.expected_logical=at;
 r.stage_checks+=out.attribute_checks;r.stage_bytes+=out.attribute_bytes;
 return req(at==out.logical);
}
static bool draw_case(unsigned c,const GLuint ids[4],volatile row_t &out,uint32_t hash){
 const auto&s=spec[c];out.units=s.units;out.variant=c;
 for(unsigned u=0;u<4;++u){
  port_xbox_gl1_active(GL_TEXTURE0+u);port_xbox_gl1_bind(GL_TEXTURE_2D,ids[u]);
  glMatrixMode(GL_TEXTURE);float m[16];matrix_for(u,m);glLoadMatrixf(m);
  glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,u?GL_ADD:GL_REPLACE);
  port_xbox_gl1_client_active(GL_TEXTURE0+u);
  port_xbox_gl1_texcoord(2,GL_FLOAT,(GLsizei)stride(s.kind[u]),view(s.kind[u]));
  if(u<s.units){glEnable(GL_TEXTURE_2D);port_xbox_gl1_enable_client(GL_TEXTURE_COORD_ARRAY);}
  else{glDisable(GL_TEXTURE_2D);port_xbox_gl1_disable_client(GL_TEXTURE_COORD_ARRAY);}
 }
 if(!req(glGetError()==GL_NO_ERROR)||!matrices())return false;
 port_xbox_gl1_active(GL_TEXTURE3);port_xbox_gl1_client_active(GL_TEXTURE2);
 glMatrixMode(GL_MODELVIEW);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 if(!req(glGetError()==GL_NO_ERROR&&!duke_gl1_stage_fixture_bytes()))return false;
 out.before=port_xbox_gl1_free_pages();
 port_xbox_gl1_elements(GL_TRIANGLES,15,GL_UNSIGNED_SHORT,indices);++r.draws;
 out.logical=duke_xbox_resource_receipt.staging_live;
 out.physical=duke_gl1_stage_fixture_bytes();out.after=port_xbox_gl1_free_pages();
 const unsigned rounded=(out.logical+4095u)&~4095u;
 if(!req(out.physical==rounded&&out.before>=out.after&&out.before-out.after==rounded/4096u))return false;
 GLint active=-1,client=-1;glGetIntegerv(GL_ACTIVE_TEXTURE,&active);glGetIntegerv(GL_CLIENT_ACTIVE_TEXTURE,&client);
 out.server_unit=(uint32_t)active;out.client_unit=(uint32_t)client;
 if(!req(glGetError()==GL_NO_ERROR&&active==GL_TEXTURE3&&client==GL_TEXTURE2))return false;
 glFinish();if(!req(glGetError()==GL_NO_ERROR)||!check_stage(c,out))return false;
 for(unsigned k=0;k<PIXELS;++k){
  uint32_t expected=0;
  if(k<5)for(unsigned u=0;u<s.units;++u)if(((k+shift[s.kind[u]])&7u)==u)expected|=color[u];
  unsigned char p[4]={};
  port_xbox_gl1_read(k<5?(GLint)center[k]:128,180,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
  out.rgb[k]=(uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16;
  out.expected[k]=expected;
  if(!req(out.rgb[k]==expected&&glGetError()==GL_NO_ERROR))return false;
  ++r.pixels;
 }
 if(!matrices()||!req(source_hash()==hash))return false;
 out.source_same=1;++r.source_checks;
 if(!req(port_xbox_gl1_present(true)))return false;
 ++r.presents;
 out.retired=duke_gl1_stage_fixture_retire();out.released=port_xbox_gl1_free_pages();
 if(!req(out.retired==out.physical&&out.released==out.before&&!duke_gl1_stage_fixture_bytes()&&glGetError()==GL_NO_ERROR))return false;
 out.complete=1;return true;
}
static bool cycle(unsigned c,uint32_t hash){
 if(!req(source_hash()==hash))return false;
 auto&out=r.cycle[c];out.before=port_xbox_gl1_free_pages();
 if(!req(!port_xbox_gl1_live()&&port_xbox_gl1_open(640,480)))return false;
 out.opened=port_xbox_gl1_free_pages();port_xbox_gl1_reset_clients();
 GLint units=0;glGetIntegerv(GL_MAX_TEXTURE_UNITS,&units);
 if(!req(units==4&&glGetError()==GL_NO_ERROR))return false;
 glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
 glDisable(GL_BLEND);glDisable(GL_LIGHTING);glDisable(GL_ALPHA_TEST);glDisable(GL_FOG);glDisable(GL_DITHER);
 port_xbox_gl1_vertex(3,GL_FLOAT,0,positions[0]);port_xbox_gl1_enable_client(GL_VERTEX_ARRAY);
 port_xbox_gl1_disable_client(GL_NORMAL_ARRAY);port_xbox_gl1_disable_client(GL_COLOR_ARRAY);
 GLuint ids[4]={};glGenTextures(4,ids);
 if(!req(glGetError()==GL_NO_ERROR))return false;
 for(unsigned u=0;u<4;++u){
  if(!req(ids[u]!=0))return false;
  for(unsigned v=0;v<u;++v)if(!req(ids[u]!=ids[v]))return false;
  port_xbox_gl1_active(GL_TEXTURE0+u);port_xbox_gl1_bind(GL_TEXTURE_2D,ids[u]);
  port_xbox_gl1_expect_mips(false);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
  port_xbox_gl1_image(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,texture_bytes[u]);
  if(!req(duke_pbgl_owner_physical(ids[u])==4096&&!duke_pbgl_owner_absent(ids[u]))||!readback_texture(u,ids))return false;
 }
 out.after_textures=port_xbox_gl1_free_pages();
 duke_gl1_index_span_t span={};
 if(!req(duke_gl1_index_span(indices,15,&span)&&span.first==FIRST&&span.count==SPAN))return false;
 for(unsigned k=0;k<CASES;++k)if(!draw_case(k,ids,out.rows[k],hash))return false;
 for(unsigned u=0;u<4;++u)if(!readback_texture(u,ids))return false;
 for(unsigned u=0;u<4;++u){
  port_xbox_gl1_active(GL_TEXTURE0+u);glDisable(GL_TEXTURE_2D);
  port_xbox_gl1_client_active(GL_TEXTURE0+u);port_xbox_gl1_disable_client(GL_TEXTURE_COORD_ARRAY);
 }
 port_xbox_gl1_disable_client(GL_VERTEX_ARRAY);
 out.before_delete=port_xbox_gl1_free_pages();
 port_xbox_gl1_delete(4,ids);out.after_delete=port_xbox_gl1_free_pages();
 // Texture owners are genuinely absent after this known test deletion.
 for(unsigned u=0;u<4;++u)if(!req(duke_pbgl_owner_absent(ids[u])&&!duke_pbgl_owner_physical(ids[u])))return false;
 if(!req(out.after_delete>=out.before_delete+4&&glGetError()==GL_NO_ERROR&&source_hash()==hash))return false;
 port_xbox_gl1_release_clients();port_xbox_gl1_close();out.closed=port_xbox_gl1_free_pages();
 out.close_ok=!port_xbox_gl1_live()&&!duke_gl1_stage_fixture_bytes();
 if(!req(out.close_ok&&source_hash()==hash))return false;
 ++r.cycles;return true;
}
static bool run(){
 if(!req(port_xbox_system_start()))return false;
 setup_source();const uint32_t hash=source_hash();
 // Warm the ordinary native display once. No synthetic success and no
 // assertion about global allocator caching across mode transitions.
 if(!req(port_xbox_gl1_open(640,480)))return false;
 port_xbox_gl1_reset_clients();port_xbox_gl1_release_clients();port_xbox_gl1_close();
 if(!req(!port_xbox_gl1_live()))return false;
 for(unsigned c=0;c<CYCLES;++c)if(!cycle(c,hash))return false;
 return req(r.cycles==CYCLES&&r.draws==CASES*CYCLES&&r.presents==r.draws&&
    r.pixels==PIXELS*r.draws&&r.matrix_checks==8u*r.draws&&
    r.texture_reads==8u*CYCLES&&r.texture_bytes==2048u*CYCLES&&r.source_checks==r.draws);
}
int main(){r.status=3;bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
