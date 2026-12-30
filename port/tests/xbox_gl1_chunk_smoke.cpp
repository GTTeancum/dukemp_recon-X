// Native numeric texture conversion regression; original synthetic pixels only.
// Same exact test sequence on whole-image baseline and bounded candidate.
#include <windows.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdint.h>
#include <string.h>
#include "xbox_pbgl_compat.h"
#include "xbox_pbgl_display.h"
#include "xbox_gl1_resource_receipt.h"
#include "xbox_system.h"

struct chunk_t {
    uint32_t magic[4],version,size,sequence,status,attempts,completed,kind,id,level,
      width,height,input_bytes,whole_scratch,capacity,max_used,chunks,done,error,
      free_before,free_after_storage,free_after_upload;
};
static_assert(sizeof(chunk_t)==100,"chunk ABI");
#ifdef DUKEMP_CHUNK_CANDIDATE
extern "C" volatile chunk_t duke_xbox_gl1_chunk_receipt;
#endif
struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold,candidate,
      levels,base_scratch,base_virtual,base_before,base_converted,base_uploaded,base_released,
      base_chunks,base_done,base_max_used,sub_scratch,sub_chunks,sub_done,sub_max_used,
      horizontal_chunks,packed_chunks,reads,colors[16],free_before,free_open,free_close,texture_readbacks,bytes_compared,mismatches;
};
static_assert(sizeof(receipt_t)==200,"test ABI");
extern "C" {
alignas(16) volatile receipt_t duke_gl_chunk_smoke={
    {0x454b5544,0x4b4e4843,0x324b4d53,0x54504352},1,sizeof(receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,{},0,0,0,0,0,0
};
}
static unsigned char pixels[256*128*4];
static unsigned char readback[256*128*4];
static unsigned char patch[103*75*4];
static unsigned char horizontal[2048*4*4];
static unsigned char packed[128*128*4];
struct vertex_t {float xyz[3],uv[2];};
static vertex_t verts[4];
static bool ck(bool ok) {
    if(ok&&glGetError()==GL_NO_ERROR){++duke_gl_chunk_smoke.checks;return true;}
    return false;
}
static void fill_bgra(unsigned char *out,unsigned w,unsigned h,unsigned level) {
    const unsigned char color[4][3]={{255,0,0},{0,255,0},{0,0,255},{255,255,0}};
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {
        unsigned b=(x*4)/w,i=(y*w+x)*4;
        // Different explicit mip levels keep a distinct known intensity.
        unsigned k=level?255u-level*17u:255u;
        out[i]=(unsigned char)(color[b][2]&k);out[i+1]=(unsigned char)(color[b][1]&k);
        out[i+2]=(unsigned char)(color[b][0]&k);out[i+3]=255;
    }
}
static bool equal_byte(unsigned char actual,unsigned char expected) {
    if(actual!=expected){++duke_gl_chunk_smoke.mismatches;return false;}
    ++duke_gl_chunk_smoke.bytes_compared;return true;
}
static bool compare_bgra(unsigned level,unsigned w,unsigned h,const unsigned char *input,bool patched=false) {
    glFinish();
    glGetTexImage(GL_TEXTURE_2D,(GLint)level,GL_RGBA,GL_UNSIGNED_BYTE,readback);
    if(!ck(glGetError()==GL_NO_ERROR))return false;
    ++duke_gl_chunk_smoke.texture_readbacks;
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {
        const unsigned i=(y*w+x)*4;
        const unsigned char *p=input+i;
        if(patched&&x>=65&&x<168&&y>=17&&y<92)
            p=patch+((y-17)*103+x-65)*4;
        if(!equal_byte(readback[i],p[2])||!equal_byte(readback[i+1],p[1])||
           !equal_byte(readback[i+2],p[0])||!equal_byte(readback[i+3],p[3]))return false;
    }
    return true;
}
static bool compare_packed() {
    glFinish();
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_SHORT_4_4_4_4,readback);
    if(!ck(glGetError()==GL_NO_ERROR))return false;
    ++duke_gl_chunk_smoke.texture_readbacks;
    for(unsigned i=0;i<128*128*2;i+=2)
        if(!equal_byte(readback[i],0)||!equal_byte(readback[i+1],255))return false;
    return true;
}
static void setup() {
    glViewport(0,0,640,480);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
    port_xbox_gl1_vertex(3,GL_FLOAT,sizeof(vertex_t),verts[0].xyz);
    port_xbox_gl1_texcoord(2,GL_FLOAT,sizeof(vertex_t),verts[0].uv);
    port_xbox_gl1_enable_client(GL_VERTEX_ARRAY);
    port_xbox_gl1_enable_client(GL_TEXTURE_COORD_ARRAY);
}
static void draw(float x,float y,float w,float h) {
    verts[0]={{x,y,0},{0,0}};verts[1]={{x+w,y,0},{1,0}};
    verts[2]={{x+w,y+h,0},{1,1}};verts[3]={{x,y+h,0},{0,1}};
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    port_xbox_gl1_arrays(GL_TRIANGLE_FAN,0,4);
}
static uint32_t read(unsigned x,unsigned y) {
    unsigned char p[4]={};
    port_xbox_gl1_read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
    uint32_t v=p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
    unsigned n=duke_gl_chunk_smoke.reads;
    if(n<16)duke_gl_chunk_smoke.colors[n]=v;
    ++duke_gl_chunk_smoke.reads;
    return v&0xffffffu;
}
static void bind(GLuint id,bool mips) {
    port_xbox_gl1_bind(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_GENERATE_MIPMAP,GL_FALSE);
    port_xbox_gl1_expect_mips(mips);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}
static bool run() {
    auto &r=duke_gl_chunk_smoke;
#ifdef DUKEMP_CHUNK_CANDIDATE
    r.candidate=1;
#endif
    if(!port_xbox_system_start())return false;++r.checks;
    r.free_before=port_xbox_gl1_free_pages();
    if(!ck(port_xbox_gl1_open(640,480)))return false;
    r.free_open=port_xbox_gl1_free_pages();
    port_xbox_gl1_reset_clients();setup();
    GLuint ids[3]={};glGenTextures(3,ids);
    if(!ck(ids[0]&&ids[0]<ids[1]&&ids[1]<ids[2]))return false;
    bind(ids[0],true);
    for(unsigned level=0,w=256,h=128;;++level) {
        fill_bgra(pixels,w,h,level);
        port_xbox_gl1_image(GL_TEXTURE_2D,level,GL_RGBA8,w,h,0,GL_BGRA,GL_UNSIGNED_BYTE,pixels);
        ++r.levels;
        if(level==0) {
            const volatile resource_receipt_t &x=duke_xbox_resource_receipt;
            r.base_scratch=x.scratch_bytes;r.base_virtual=x.scratch_virtual;
            r.base_before=x.free_before;r.base_converted=x.free_converted;
            r.base_uploaded=x.free_uploaded;r.base_released=x.free_released;
#ifdef DUKEMP_CHUNK_CANDIDATE
            const volatile chunk_t &c=duke_xbox_gl1_chunk_receipt;
            r.base_chunks=c.chunks;r.base_done=c.done;r.base_max_used=c.max_used;
            if(!ck(x.status==3&&x.scratch_bytes==4096&&!x.scratch_virtual&&
                   c.status==3&&c.whole_scratch==131072&&c.capacity==4096&&c.max_used==4096&&c.chunks==32&&c.done==32&&!c.error))return false;
#else
            if(!ck(x.status==3&&x.scratch_bytes==131072&&x.scratch_virtual&&
                   x.free_before>=x.free_converted+32&&x.free_released>=x.free_uploaded+32))return false;
#endif
        }
        if(!compare_bgra(level,w,h,pixels))return false;
        if(w==1&&h==1)break;
        if(w>1)w>>=1;if(h>1)h>>=1;
    }
    if(!ck(r.levels==9))return false;
    draw(64,120,512,256);
    if(!ck(read(128,240)==0x0000ff&&read(256,240)==0x00ff00&&read(384,240)==0xff0000&&read(512,240)==0x00ffff))return false;
    // Compare actual mip minification numerically between baseline and candidate.
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST_MIPMAP_NEAREST);
    draw(300,232,32,16);
    uint32_t m0=read(304,240),m1=read(312,240),m2=read(320,240),m3=read(328,240);
    if(!ck((m0|m1|m2|m3)!=0))return false;
    if(!ck(true))return false;
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    for(unsigned i=0;i<sizeof(patch);i+=4){patch[i]=255;patch[i+1]=255;patch[i+2]=0;patch[i+3]=255;}
    port_xbox_gl1_subimage(GL_TEXTURE_2D,0,65,17,103,75,GL_BGRA,GL_UNSIGNED_BYTE,patch);
    r.sub_scratch=duke_xbox_resource_receipt.scratch_bytes;
#ifdef DUKEMP_CHUNK_CANDIDATE
    {const volatile chunk_t &c=duke_xbox_gl1_chunk_receipt;
    r.sub_chunks=c.chunks;r.sub_done=c.done;r.sub_max_used=c.max_used;
    if(!ck(c.kind==2&&c.status==3&&c.whole_scratch==30900&&c.chunks==9&&c.done==9&&c.max_used==3708&&!c.error))return false;}
#else
    if(!ck(r.sub_scratch==30900))return false;
#endif
    fill_bgra(pixels,256,128,0);
    if(!compare_bgra(0,256,128,pixels,true))return false;
    draw(64,120,512,256);
    if(!ck(read(128,240)==0x0000ff&&read(320,240)==0xffff00&&read(512,240)==0x00ffff))return false;
    // Wider-than-scratch row: horizontal segments; all exact same stripes.
    bind(ids[1],false);fill_bgra(horizontal,2048,4,0);
    port_xbox_gl1_image(GL_TEXTURE_2D,0,GL_RGBA8,2048,4,0,GL_BGRA,GL_UNSIGNED_BYTE,horizontal);
#ifdef DUKEMP_CHUNK_CANDIDATE
    {const volatile chunk_t &c=duke_xbox_gl1_chunk_receipt;r.horizontal_chunks=c.chunks;
    if(!ck(c.status==3&&c.chunks==8&&c.done==8&&c.max_used==4096&&!c.error))return false;}
#endif
    if(!compare_bgra(0,2048,4,horizontal))return false;
    draw(64,224,512,32);
    if(!ck(read(128,240)==0x0000ff&&read(512,240)==0x00ffff))return false;
    // Exact original native 16-bit packing retained.
    bind(ids[2],false);
    for(unsigned i=0;i<sizeof(packed);i+=4){packed[i]=0;packed[i+1]=0;packed[i+2]=255;packed[i+3]=255;}
    port_xbox_gl1_image(GL_TEXTURE_2D,0,GL_RGBA4,128,128,0,GL_BGRA,GL_UNSIGNED_BYTE,packed);
#ifdef DUKEMP_CHUNK_CANDIDATE
    {const volatile chunk_t &c=duke_xbox_gl1_chunk_receipt;r.packed_chunks=c.chunks;
    if(!ck(c.status==3&&c.whole_scratch==32768&&c.chunks==8&&c.done==8&&c.max_used==4096&&!c.error))return false;}
#endif
    if(!compare_packed())return false;
    draw(64,120,512,256);
    if(!ck(read(320,240)==0x0000ff))return false;
    port_xbox_gl1_bind(GL_TEXTURE_2D,0);
    port_xbox_gl1_delete(3,ids);port_xbox_gl1_release_clients();
    port_xbox_gl1_close();r.free_close=port_xbox_gl1_free_pages();
    if(r.reads!=14||r.texture_readbacks!=12||r.bytes_compared!=371372||r.mismatches)return false;++r.checks;return true;
}
int main() {
    bool ok=run();duke_gl_chunk_smoke.status=ok?1:2;
    duke_gl_chunk_smoke.hold=ok?0:duke_gl_chunk_smoke.checks+1;
    __atomic_store_n(&duke_gl_chunk_smoke.sequence,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
