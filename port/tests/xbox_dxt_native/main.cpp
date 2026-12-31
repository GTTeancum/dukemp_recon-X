#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#define GL_GLEXT_PROTOTYPES
#include <pbgl.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdint.h>
#include <string.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"
#include "xbox_pbgl_dxt.h"
#include "xbox_dxt_codec.h"
extern "C" uint32_t duke_pbgl_owner_physical(unsigned);
extern "C" uint32_t duke_pbgl_owner_absent(unsigned);
struct Receipt{uint32_t magic[4],version,size,seq,status,checks,hold,gl_error,readbacks,max_diff,large_direct,large_dxt,free0,free_direct,free_dxt,free_end,blocks,mips,updates,closes;};
static_assert(sizeof(Receipt)==92,"native dxt receipt ABI");
extern "C" {alignas(16) volatile Receipt duke_dxt_native_fixture={{0x454b5544,0x4e545844,0x314c4758,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt&r=duke_dxt_native_fixture;
static bool ck(bool b){++r.checks;GLenum e=glGetError();if(e!=GL_NO_ERROR)r.gl_error=e;if(!b||e!=GL_NO_ERROR){r.hold=r.checks;return false;}return true;}
static unsigned avail(){MM_STATISTICS s={};s.Length=sizeof(s);return NT_SUCCESS(MmQueryStatistics(&s))?s.AvailablePages:UINT32_MAX;}
struct Vertex{float x,y,z,u,v;unsigned char rgba[4];};
static Vertex*vertices;
static void quad(GLuint id,GLint filter,GLint wrap,GLenum env,bool blend,float span=1.f){
 glBindTexture(GL_TEXTURE_2D,id);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,filter);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,filter>=GL_NEAREST_MIPMAP_NEAREST?GL_NEAREST:filter);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrap);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrap);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,env);
 if(blend){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);}else glDisable(GL_BLEND);
 glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 Vertex v[6]={{80,80,0,0,0,{255,255,255,255}},{208,80,0,span,0,{255,255,255,255}},{208,208,0,span,span,{255,255,255,255}},{80,80,0,0,0,{255,255,255,255}},{208,208,0,span,span,{255,255,255,255}},{80,208,0,0,span,{255,255,255,255}}};memcpy(vertices,v,sizeof v);
 glDrawArrays(GL_TRIANGLES,0,6);glFinish();
}
static const int coords[][2]={{96,96},{176,96},{96,176},{176,176},{142,142},{145,145},{112,128},{160,128}};
static bool samples(unsigned char out[8][4]){for(unsigned i=0;i<8;++i){glReadPixels(coords[i][0],coords[i][1],1,1,GL_RGBA,GL_UNSIGNED_BYTE,out[i]);++r.readbacks;if(!ck(true))return false;}return true;}
static bool compare(GLuint direct,GLuint dxt,GLint filter,GLint wrap,GLenum env,bool blend,unsigned limit,float span=1.f){unsigned char a[8][4],b[8][4];quad(direct,filter,wrap,env,blend,span);if(!samples(a))return false;quad(dxt,filter,wrap,env,blend,span);if(!samples(b))return false;for(unsigned i=0;i<8;++i)for(unsigned j=0;j<3;++j){unsigned e=a[i][j]>b[i][j]?a[i][j]-b[i][j]:b[i][j]-a[i][j];if(e>r.max_diff)r.max_diff=e;if(!ck(e<=limit))return false;}return true;}
struct Enc{const unsigned char*p;unsigned w,h;port_xbox_dxt_mode mode;bool opaque;};
static int encode(void *ctx,unsigned bx,unsigned by,const unsigned char*,unsigned n,unsigned char*out){auto*p=(Enc*)ctx;if(n!=port_xbox_dxt_block_bytes(p->mode))return 0;++r.blocks;return port_xbox_dxt_encode_block({4,false,p->opaque,false},p->p,p->w,p->h,bx,by,p->mode,out);}
static int replace_solid(void *ctx,unsigned,unsigned,const unsigned char*old,unsigned n,unsigned char*out){if(!old||!ctx)return 0;memcpy(out,ctx,n);++r.blocks;return 1;}
static int raw_repeat(void *ctx,unsigned,unsigned,const unsigned char*,unsigned n,unsigned char*out){memcpy(out,ctx,n);++r.blocks;return 1;}
static unsigned char rgba[8*8*4];
static void pattern(bool alpha){for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x){unsigned char*p=rgba+4*(8*y+x);unsigned c=(x/4)+(y/4)*2;p[0]=(c==0||c==3)?255:0;p[1]=(c==1||c==3)?255:0;p[2]=(c==2||c==3)?255:0;p[3]=alpha?(unsigned char)((x%4+4*(y%4))*17):255;}}
static void bind(GLuint id,bool mips){glBindTexture(GL_TEXTURE_2D,id);glTexParameteri(GL_TEXTURE_2D,GL_EXPECT_MIPMAPS_PBGL,mips?1:0);}
static bool init(){if(!port_xbox_system_start()||!port_xbox_gl1_open(640,480))return false;vertices=(Vertex*)pbgl_alloc(6*sizeof(Vertex));if(!ck(vertices!=nullptr))return false;glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glEnable(GL_TEXTURE_2D);glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_TEXTURE_COORD_ARRAY);glEnableClientState(GL_COLOR_ARRAY);glVertexPointer(3,GL_FLOAT,sizeof(Vertex),&vertices->x);glTexCoordPointer(2,GL_FLOAT,sizeof(Vertex),&vertices->u);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(Vertex),vertices->rgba);return ck(true);}
static bool run(){if(!init())return false;GLuint names[2]={};glGenTextures(2,names);if(!ck(names[0]&&names[1]))return false;
 for(unsigned pass=0;pass<2;++pass){bool alpha=pass!=0;pattern(alpha);auto mode=alpha?PORT_XBOX_DXT5:PORT_XBOX_DXT1;unsigned hw=alpha?DUKE_PBGL_DXT5:DUKE_PBGL_DXT1;
 bind(names[0],false);glTexImage2D(GL_TEXTURE_2D,0,alpha?GL_RGBA8:GL_RGB8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);if(!ck(true))return false;
 bind(names[1],false);if(!ck(duke_pbgl_dxt_begin(hw,8,8,1)==GL_NO_ERROR))return false;Enc ctx={rgba,8,8,mode,!alpha};if(!ck(duke_pbgl_dxt_upload(0,8,8,encode,&ctx)==GL_NO_ERROR))return false;
 unsigned info[6];if(!ck(duke_pbgl_dxt_info(0,info)&&info[0]==hw&&info[1]==8&&info[2]==8&&info[3]==(alpha?64:32)&&info[4]==1))return false;
 if(!alpha){glTexImage2D(GL_TEXTURE_2D,1,GL_RGB8,4,4,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);if(!ck(glGetError()==GL_INVALID_OPERATION))return false;glGenerateMipmap(GL_TEXTURE_2D);if(!ck(glGetError()==GL_INVALID_OPERATION))return false;unsigned char pal[128]={};glColorTableEXT(GL_TEXTURE_2D,GL_RGBA8,32,GL_RGBA,GL_UNSIGNED_BYTE,pal);if(!ck(glGetError()==GL_INVALID_OPERATION))return false;glGetTexImage(GL_TEXTURE_2D,0,GL_RGB,GL_UNSIGNED_BYTE,pal);if(!ck(glGetError()==GL_INVALID_OPERATION))return false;glTexSubImage2D(GL_TEXTURE_2D,0,0,0,4,4,GL_RGBA,GL_UNSIGNED_BYTE,rgba);if(!ck(glGetError()==GL_INVALID_OPERATION))return false;if(!ck(duke_pbgl_dxt_info(0,info)&&info[0]==hw&&info[4]==1))return false;}
 if(!compare(names[0],names[1],GL_NEAREST,GL_CLAMP_TO_EDGE,GL_REPLACE,alpha,alpha?24:0)||!compare(names[0],names[1],GL_LINEAR,GL_REPEAT,GL_MODULATE,alpha,alpha?28:3,2.f))return false;
 // Replace one full original block with cyan; compare actual GPU outputs.
 unsigned char cyan[64];for(unsigned i=0;i<16;++i){cyan[4*i]=0;cyan[4*i+1]=255;cyan[4*i+2]=255;cyan[4*i+3]=255;}unsigned char bc[16];if(!ck(port_xbox_dxt_encode_block({4,false,!alpha,false},cyan,4,4,0,0,mode,bc)))return false;
 bind(names[0],false);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,4,4,GL_RGBA,GL_UNSIGNED_BYTE,cyan);if(!ck(true))return false;bind(names[1],false);if(!ck(duke_pbgl_dxt_update(0,0,0,4,4,replace_solid,bc)==GL_NO_ERROR))return false;++r.updates;if(!compare(names[0],names[1],GL_NEAREST,GL_CLAMP_TO_EDGE,GL_REPLACE,alpha,alpha?24:0))return false;
 glBindTexture(GL_TEXTURE_2D,0);glDeleteTextures(2,names);if(!ck(duke_pbgl_owner_absent(names[0])&&duke_pbgl_owner_absent(names[1])))return false;r.closes+=2;
 glGenTextures(2,names);if(!ck(names[0]&&names[1]))return false;}
 // Every source mip explicitly provided, including one-block tails.
 bind(names[0],true);bind(names[1],true);if(!ck(duke_pbgl_dxt_begin(DUKE_PBGL_DXT1,8,8,4)==GL_NO_ERROR))return false;
 for(unsigned lev=0,w=8;lev<4;++lev,w=w>1?w/2:1){for(unsigned i=0;i<w*w;++i){rgba[4*i]=lev==0?255:0;rgba[4*i+1]=lev==1?255:0;rgba[4*i+2]=lev>=2?255:0;rgba[4*i+3]=255;}bind(names[0],true);glTexImage2D(GL_TEXTURE_2D,lev,GL_RGB8,w,w,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);if(!ck(true))return false;bind(names[1],true);Enc ctx={rgba,w,w,PORT_XBOX_DXT1,true};if(!ck(duke_pbgl_dxt_upload(lev,w,w,encode,&ctx)==GL_NO_ERROR))return false;unsigned q[6];if(!ck(duke_pbgl_dxt_info(lev,q)&&q[3]==(lev?8:32)&&q[4]==lev+1&&q[5]==56))return false;++r.mips;}
 if(!compare(names[0],names[1],GL_NEAREST_MIPMAP_NEAREST,GL_REPEAT,GL_REPLACE,false,2,32.f))return false;glBindTexture(GL_TEXTURE_2D,0);glDeleteTextures(2,names);if(!ck(duke_pbgl_owner_absent(names[0])&&duke_pbgl_owner_absent(names[1])))return false;r.closes+=2;
 // Actual physical 512-square storage A/B, no whole 1MiB CPU input.
 glGenTextures(2,names);if(!ck(names[0]&&names[1]))return false;r.free0=avail();bind(names[0],false);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,512,512,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);r.large_direct=duke_pbgl_owner_physical(names[0]);r.free_direct=avail();if(!ck(r.large_direct==1048576u))return false;glBindTexture(GL_TEXTURE_2D,0);glDeleteTextures(1,names);if(!ck(duke_pbgl_owner_absent(names[0])))return false;++r.closes;
 bind(names[1],false);if(!ck(duke_pbgl_dxt_begin(DUKE_PBGL_DXT5,512,512,1)==GL_NO_ERROR))return false;r.large_dxt=duke_pbgl_owner_physical(names[1]);r.free_dxt=avail();if(!ck(r.large_dxt==262144u))return false;
 unsigned char block[64],bc[16];memset(block,255,64);if(!ck(port_xbox_dxt_encode_block({4,false,false,false},block,4,4,0,0,PORT_XBOX_DXT5,bc)))return false;if(!ck(duke_pbgl_dxt_upload(0,512,512,raw_repeat,bc)==GL_NO_ERROR))return false;
 glBindTexture(GL_TEXTURE_2D,0);glDeleteTextures(1,names+1);r.free_end=avail();if(!ck(duke_pbgl_owner_absent(names[1])))return false;++r.closes;return ck(r.free_direct+256<=r.free0&&r.free_dxt+64<=r.free0&&r.free_end==r.free0);}
int main(){r.status=3;bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
