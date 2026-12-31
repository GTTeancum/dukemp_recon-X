// Actual native bounded conversion fixture; all source pixels synthetic.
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
struct small_t {uint32_t magic[4],version,size,sequence,uses,last_bytes,max_bytes,source_bytes,free_before,free_after;};
extern "C" volatile small_t duke_xbox_small_convert_receipt;
struct fixture_t {uint32_t magic[4],version,size,seq,status,checks,hold,uses,peak,compared,reads,closed;};
static_assert(sizeof(fixture_t)==60,"fixture ABI");
extern "C" {alignas(16) volatile fixture_t duke_small_conversion_fixture={
 {0x454b5544,0x53434f4e,0x314c4758,0x54504352},1,sizeof(fixture_t)
};}
static volatile fixture_t&r=duke_small_conversion_fixture;
static unsigned char in[4096],expected[4096],readback[4096];
static bool ck(bool x){++r.checks;if(!x){r.hold=r.checks;return false;}return true;}
static void fill(unsigned n,unsigned seed){for(unsigned i=0;i<n;++i){in[i*4]=(unsigned char)(i+seed*17);in[i*4+1]=(unsigned char)(i*3+seed);in[i*4+2]=(unsigned char)(i*7+seed*5);in[i*4+3]=(unsigned char)(i*11+seed*3);expected[i*4]=in[i*4+2];expected[i*4+1]=in[i*4+1];expected[i*4+2]=in[i*4];expected[i*4+3]=in[i*4+3];}}
static bool note(unsigned uses,unsigned bytes){const auto &v=duke_xbox_small_convert_receipt;return ck(v.uses==uses&&v.last_bytes==bytes&&v.free_before==v.free_after&&!(v.sequence&1)&&duke_xbox_resource_receipt.scratch_bytes==bytes&&duke_xbox_resource_receipt.scratch_virtual==0);}
static bool match(unsigned level,unsigned n){glFinish();memset(readback,0x5a,sizeof(readback));glGetTexImage(GL_TEXTURE_2D,level,GL_RGBA,GL_UNSIGNED_BYTE,readback);if(!ck(glGetError()==GL_NO_ERROR&&!memcmp(expected,readback,n*4)))return false;r.compared+=n*4;++r.reads;return true;}
static void bind(GLuint id,bool mips){port_xbox_gl1_bind(GL_TEXTURE_2D,id);port_xbox_gl1_expect_mips(mips);glTexParameteri(GL_TEXTURE_2D,GL_GENERATE_MIPMAP,GL_FALSE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);}
static bool run(){
 if(!ck(port_xbox_system_start()&&port_xbox_gl1_open(640,480)))return false;GLuint ids[3]={};glGenTextures(3,ids);
 bind(ids[0],true);fill(1024,1);port_xbox_gl1_image(GL_TEXTURE_2D,0,GL_RGBA8,32,32,0,GL_BGRA,GL_UNSIGNED_BYTE,in);
 if(!note(1,4096)||!match(0,1024))return false;
 fill(256,2);port_xbox_gl1_image(GL_TEXTURE_2D,1,GL_RGBA8,16,16,0,GL_BGRA,GL_UNSIGNED_BYTE,in);
 if(!note(2,1024)||!match(1,256))return false;
 bind(ids[1],false);fill(64,3);port_xbox_gl1_image(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_BGRA,GL_UNSIGNED_BYTE,in);
 if(!note(3,256)||!match(0,64))return false;
 unsigned char base[256];memcpy(base,expected,256);fill(12,4);port_xbox_gl1_subimage(GL_TEXTURE_2D,0,2,3,4,3,GL_BGRA,GL_UNSIGNED_BYTE,in);
 if(!note(4,48))return false;
 for(unsigned y=0;y<3;++y)memcpy(base+((y+3)*8+2)*4,expected+y*16,16);
 memcpy(expected,base,256);if(!match(0,64))return false;
 bind(ids[2],false);fill(16,5);memcpy(in,expected,64);port_xbox_gl1_image(GL_TEXTURE_2D,0,GL_RGBA8,4,4,0,GL_RGBA,GL_UNSIGNED_BYTE,in);
 if(!ck(duke_xbox_small_convert_receipt.uses==4&&duke_xbox_resource_receipt.scratch_bytes==0)||!match(0,16))return false;
 bind(ids[0],true);fill(1024,1);if(!match(0,1024))return false;
 r.uses=duke_xbox_small_convert_receipt.uses;r.peak=duke_xbox_small_convert_receipt.max_bytes;
 if(!ck(r.uses==4&&r.peak==4096&&r.reads==6&&r.compared==9792))return false;
 port_xbox_gl1_delete(3,ids);port_xbox_gl1_release_clients();port_xbox_gl1_close();r.closed=!port_xbox_gl1_live();return ck(r.closed);
}
int main(){r.status=3;bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
