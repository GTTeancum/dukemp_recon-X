// Detached synthetic PBGL small-texture page owner qualification.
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
extern "C" int duke_pbkit_color_request(unsigned),duke_pbgl_context_retained(void),duke_pbgl_small_request(unsigned);
extern "C" uint32_t duke_pbgl_owner_storage(GLuint,uint32_t[6]),duke_pbgl_owner_absent(GLuint);
enum {N=41};
struct row_t{uint32_t enabled,before,opened,full,closed,logical,owner_pages,backing,classes[4],reads,bytes,gpu,nonlast_pages,last_pages,pair_first_pages,pair_last_pages,reuses,mip_reads,palette_migrations,invalid_preserved;};
struct receipt_t{uint32_t magic[4],version,size,seq,status,checks,hold,cycles;row_t row[4];};
extern "C"{alignas(16) volatile receipt_t duke_small_texture_fixture={{0x454b5544,0x4c414253,0x314c4758,0x54504352},1,sizeof(receipt_t),0,0,0,0,0,{}};}
static auto&r=duke_small_texture_fixture;
static bool ck(bool v){++r.checks;if(!v){r.hold=r.checks;return false;}return true;}
static unsigned char data[4096],got[4096];
static uint32_t rgb(unsigned k){return ((k*31u+17u)&255u)|(((k*47u+35u)&255u)<<8)|(((k*67u+71u)&255u)<<16);}
static void pattern(unsigned k,unsigned n){uint32_t c=rgb(k);for(unsigned i=0;i<n;++i){data[4*i]=(unsigned char)c;data[4*i+1]=(unsigned char)(c>>8);data[4*i+2]=(unsigned char)(c>>16);data[4*i+3]=(unsigned char)(i*13u+k*7u);}}
static void bind(GLuint id){glBindTexture(GL_TEXTURE_2D,id);}
static bool put(GLuint id,unsigned w,unsigned h,unsigned k,int level=0){pattern(k,w*h);bind(id);glTexImage2D(GL_TEXTURE_2D,level,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,data);return ck(glGetError()==GL_NO_ERROR&&glIsTexture(id));}
static bool match(volatile row_t&c,GLuint id,unsigned w,unsigned h,unsigned k,int level=0){pattern(k,w*h);memset(got,0x5a,sizeof(got));bind(id);glGetTexImage(GL_TEXTURE_2D,level,GL_RGBA,GL_UNSIGNED_BYTE,got);if(!ck(glGetError()==GL_NO_ERROR&&!memcmp(data,got,w*h*4)))return false;++c.reads;c.bytes+=w*h*4;return true;}
static bool query(GLuint id,uint32_t o[6]){return ck(duke_pbgl_owner_storage(id,o)==1&&o[2]&&!(o[2]&4095u)&&o[4]&&o[5]==(o[4]==1?o[2]:0));}
static bool drop(GLuint id,uint32_t &pages){uint32_t o[6]={};if(!query(id,o))return false;glFinish();uint32_t a=port_xbox_gl1_free_pages();glDeleteTextures(1,&id);glFinish();uint32_t b=port_xbox_gl1_free_pages();if(!ck(glGetError()==GL_NO_ERROR&&b>=a&&b-a==o[5]/4096u&&!glIsTexture(id)&&duke_pbgl_owner_absent(id)==1&&!duke_pbgl_owner_storage(id,o)))return false;pages=b-a;return true;}
struct vertex{float x,y,z,u,v;};
static bool pixel(int x,int y,uint32_t expected){unsigned char p[4]={};glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);return ck(glGetError()==GL_NO_ERROR&&((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16))==expected);}
static bool gpu(volatile row_t&c,const GLuint*ids,const unsigned*pat,bool linear){vertex*v=(vertex*)pbgl_alloc(N*6*sizeof(vertex));if(!ck(v))return false;
 for(unsigned i=0;i<N;++i){float x=(float)(20+(i%10)*60),y=(float)(20+(i/10)*80),u=linear?0.0f:0.5f;vertex q[6]={{x,y,0,u,u},{x+24,y,0,u,u},{x+24,y+24,0,u,u},{x,y,0,u,u},{x+24,y+24,0,u,u},{x,y+24,0,u,u}};memcpy(v+i*6,q,sizeof(q));}
 glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_TEXTURE_COORD_ARRAY);glVertexPointer(3,GL_FLOAT,sizeof(vertex),&v->x);glTexCoordPointer(2,GL_FLOAT,sizeof(vertex),&v->u);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
 for(unsigned i=0;i<N;++i){bind(ids[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,linear?GL_LINEAR:GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,linear?GL_LINEAR:GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glDrawArrays(GL_TRIANGLES,i*6,6);}glFinish();if(!ck(glGetError()==GL_NO_ERROR))return false;
 for(unsigned i=0;i<N;++i){int x=20+(i%10)*60,y=20+(i/10)*80;if(!pixel(x+12,y+12,rgb(pat[i]))||!pixel(x+31,y+12,0))return false;c.gpu+=2;}
 glDisableClientState(GL_TEXTURE_COORD_ARRAY);glDisableClientState(GL_VERTEX_ARRAY);glDisable(GL_TEXTURE_2D);bind(0);glFinish();pbgl_free(v);return ck(glGetError()==GL_NO_ERROR);}
static bool cycle(unsigned row,bool enabled){auto&c=r.row[row];c.enabled=enabled;c.before=port_xbox_gl1_free_pages();if(!ck(c.before&&!port_xbox_gl1_live()&&!duke_pbgl_context_retained()&&duke_pbgl_small_request(enabled)&&duke_pbkit_color_request(2)))return false;pb_size(256u*1024u);if(!ck(port_xbox_gl1_open(640,480)))return false;c.opened=port_xbox_gl1_free_pages();
 GLuint ids[N]={};unsigned w[N],h[N],pat[N];glGenTextures(N,ids);if(!ck(glGetError()==GL_NO_ERROR))return false;
 for(unsigned i=0;i<N;++i){w[i]=i<29?(i&1?8:4):i<31?8:16;h[i]=i<29?(i&1?8:4):i<36?16:32;pat[i]=i+1;bind(ids[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);if(!put(ids[i],w[i],h[i],pat[i])||!match(c,ids[i],w[i],h[i],pat[i]))return false;}
 c.full=port_xbox_gl1_free_pages();uint32_t count[65]={},live[65]={},cls[65]={};for(unsigned i=0;i<=N;++i){GLuint id=i?ids[i-1]:0;uint32_t o[6]={};if(!query(id,o))return false;unsigned size=i?w[i-1]*h[i-1]*4:64,cl=size<=256?0:size<=512?1:size<=1024?2:3;++c.logical;++c.classes[cl];if(enabled){if(!ck(o[0]==2&&o[1]>0&&o[1]<=64&&o[2]==4096&&o[3]==(256u<<cl)))return false;if(!count[o[1]]){++c.owner_pages;c.backing+=o[2];live[o[1]]=o[4];cls[o[1]]=cl;}if(!ck(live[o[1]]==o[4]&&cls[o[1]]==cl))return false;++count[o[1]];}else{if(!ck(o[0]==1&&!o[1]&&o[2]==4096&&o[4]==1))return false;++c.owner_pages;c.backing+=o[2];}}
 if(!ck(c.logical==42&&c.classes[0]==30&&c.classes[1]==2&&c.classes[2]==5&&c.classes[3]==5&&c.owner_pages==(enabled?8u:42u)))return false;for(unsigned j=1;j<=64;++j)if(count[j]&&!ck(count[j]==live[j]))return false;
 if(!gpu(c,ids,pat,false)||!gpu(c,ids,pat,true))return false;
 uint32_t pages=0;GLuint old=ids[0];if(!drop(old,pages))return false;c.nonlast_pages=pages;if(!ck(pages==(enabled?0u:1u))||!match(c,ids[1],w[1],h[1],pat[1]))return false;glGenTextures(1,&ids[0]);if(!ck(ids[0]==old))return false;++c.reuses;pat[0]=80;if(!put(ids[0],4,4,pat[0])||!match(c,ids[0],4,4,pat[0]))return false;
 old=ids[40];if(!drop(old,pages))return false;c.last_pages=pages;if(!ck(pages==1))return false;glGenTextures(1,&ids[40]);if(!ck(ids[40]==old))return false;++c.reuses;if(!put(ids[40],w[40],h[40],pat[40]))return false;
 GLuint oldpair[2]={ids[36],ids[37]};if(!drop(oldpair[0],pages))return false;c.pair_first_pages=pages;if(!ck(pages==(enabled?0u:1u))||!match(c,ids[37],w[37],h[37],pat[37])||!drop(oldpair[1],pages))return false;c.pair_last_pages=pages;if(!ck(pages==1))return false;glGenTextures(2,&ids[36]);if(!ck(ids[36]==oldpair[0]&&ids[37]==oldpair[1]))return false;c.reuses+=2;if(!put(ids[36],w[36],h[36],pat[36])||!put(ids[37],w[37],h[37],pat[37]))return false;
 bind(ids[0]);glTexParameteri(GL_TEXTURE_2D,GL_EXPECT_MIPMAPS_PBGL,1);if(!put(ids[0],2,2,81,1)||!put(ids[0],1,1,82,2)||!match(c,ids[0],4,4,80)||!match(c,ids[0],2,2,81,1)||!match(c,ids[0],1,1,82,2))return false;c.mip_reads=3;
 glTexParameteri(GL_TEXTURE_2D,GL_EXPECT_MIPMAPS_PBGL,0);uint32_t o[6]={};if(!put(ids[0],32,32,83)||!query(ids[0],o)||!ck(o[0]==1&&o[2]==4096)||!match(c,ids[0],32,32,83)||!put(ids[0],4,4,80)||!query(ids[0],o)||!ck(o[0]==(enabled?2u:1u)))return false;
 bind(ids[1]);unsigned char pal[128]={};glColorTableEXT(GL_TEXTURE_2D,GL_RGBA,32,GL_RGBA,GL_UNSIGNED_BYTE,pal);if(!ck(glGetError()==GL_NO_ERROR)||!query(ids[1],o)||!ck(o[0]==1)||!match(c,ids[1],w[1],h[1],pat[1]))return false;++c.palette_migrations;
 bind(ids[2]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w[2],h[2],0,GL_RGBA,GL_FLOAT,data);if(!ck(glGetError()==GL_INVALID_OPERATION)||!match(c,ids[2],w[2],h[2],pat[2]))return false;++c.invalid_preserved;if(!gpu(c,ids,pat,false))return false;
 glFinish();glDeleteTextures(N,ids);glFinish();if(!ck(glGetError()==GL_NO_ERROR))return false;for(unsigned i=0;i<N;++i)if(!ck(!glIsTexture(ids[i])&&duke_pbgl_owner_absent(ids[i])==1))return false;port_xbox_gl1_close();c.closed=port_xbox_gl1_free_pages();if(!ck(!port_xbox_gl1_live()&&!duke_pbgl_context_retained()&&duke_pbgl_small_request(0)))return false;++r.cycles;return true;}
static int32_t cost(const volatile row_t&c){return (int32_t)c.before-(int32_t)c.full;}static bool near(int32_t x,int32_t y){return x>=y-1&&x<=y+1;}
int main(){bool ok=ck(port_xbox_system_start());const bool m[]={false,false,true,false};for(unsigned i=0;i<4&&ok;++i)ok=cycle(i,m[i]);if(ok){ok=ck(r.cycles==4&&r.row[1].backing-r.row[2].backing==34u*4096u&&near(cost(r.row[1])-cost(r.row[2]),34)&&near(cost(r.row[3])-cost(r.row[2]),34)&&near(cost(r.row[1]),cost(r.row[3])));for(unsigned i=1;i<4&&ok;++i)ok=ck(near((int32_t)r.row[i].closed,(int32_t)r.row[i].before)&&r.row[i].gpu==246&&r.row[i].mip_reads==3&&r.row[i].reuses==4&&r.row[i].palette_migrations==1&&r.row[i].invalid_preserved==1);}
 r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
