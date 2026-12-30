// Real native GL1 memory owner test using synthetic solid pixel data only.
// Verifies actual expected mip storage and release of real temporary pages.
#include <windows.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdint.h>
#include <string.h>
#include "xbox_pbgl_compat.h"
#include "xbox_gl1_resource_receipt.h"
#include "xbox_pbgl_display.h"
#include "xbox_system.h"

struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold;
    uint32_t texture_id,levels,base_scratch,base_virtual,before,converted,uploaded,released,
             gpu_free_after,draw_arena,draw_peak,draw_allocs,pixel0,pixel1,
             framebuffer,width,height,pitch,texture_deleted;
};
static_assert(sizeof(receipt_t)==116,"receipt width");
extern "C" {
alignas(16) volatile receipt_t duke_gl_resource_smoke={
    {0x454b5544,0x43525352,0x324d4b53,0x54504352},1,sizeof(receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
static unsigned char pixels[128*128*4]; // synthetic BGRA, not game data
struct vertex_t { float xyz[3],uv[2]; };
static const vertex_t verts[]={
    {{80,100,0},{0,0}},{{280,100,0},{1,0}},{{280,300,0},{1,1}},{{80,300,0},{0,1}},
    {{360,228,0},{0,0}},{{384,228,0},{1,0}},{{384,252,0},{1,1}},{{360,252,0},{0,1}}
};
static bool ck(bool ok) {
    if(ok && glGetError()==GL_NO_ERROR) { duke_gl_resource_smoke.checks++;return true; }
    return false;
}
static uint32_t color(unsigned x,unsigned y) {
    unsigned char p[4]={};
    port_xbox_gl1_read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
    return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static bool run() {
    if (!port_xbox_system_start()) return false;
    duke_gl_resource_smoke.checks++;
    if (!port_xbox_gl1_open(640,480)) return false;
    port_xbox_gl1_reset_clients();duke_gl_resource_smoke.checks++;
    if (!ck(port_xbox_gl1_complete_mip_limit()==2048)) return false;
    for(unsigned i=0;i<sizeof(pixels);i+=4) {
        pixels[i]=0;pixels[i+1]=128;pixels[i+2]=255;pixels[i+3]=255;
    }
    GLuint texture=0;
    glGenTextures(1,&texture);
    if (!ck(texture!=0)) return false;
    duke_gl_resource_smoke.texture_id=texture;
    port_xbox_gl1_bind(GL_TEXTURE_2D,texture);
    port_xbox_gl1_expect_mips(true);
    GLint hint=0;
    glGetTexParameteriv(GL_TEXTURE_2D,GL_EXPECT_MIPMAPS_PBGL,&hint);
    if (!ck(hint==1)) return false;
    for (int level=0,w=128;w>=1;++level,w>>=1) {
        port_xbox_gl1_image(GL_TEXTURE_2D,level,GL_RGBA8,w,w,0,GL_BGRA,GL_UNSIGNED_BYTE,pixels);
        duke_gl_resource_smoke.levels++;
        const volatile resource_receipt_t &r=duke_xbox_resource_receipt;
        if (level==0) {
            duke_gl_resource_smoke.base_scratch=r.scratch_bytes;
            duke_gl_resource_smoke.base_virtual=r.scratch_virtual;
            duke_gl_resource_smoke.before=r.free_before;duke_gl_resource_smoke.converted=r.free_converted;
            duke_gl_resource_smoke.uploaded=r.free_uploaded;duke_gl_resource_smoke.released=r.free_released;
            // The bounded conversion uses existing static scratch, not a
            // temporary full-image commit. Persistent texture allocation is separate.
            if (!ck(r.scratch_bytes==4096&&r.scratch_virtual==0&&
                    r.free_before==r.free_converted&&r.free_released==r.free_uploaded)) return false;
        }
        if (!ck(r.status==3&&r.id==texture&&r.level==(uint32_t)level&&r.width==(uint32_t)w&&
                r.expected_mips==1&&r.completed==(uint32_t)(level+1))) return false;
    }
    if (!ck(duke_gl_resource_smoke.levels==8)) return false;
    port_xbox_gl1_subimage(GL_TEXTURE_2D,0,0,0,128,128,GL_BGRA,GL_UNSIGNED_BYTE,pixels);
    if (!ck(duke_xbox_resource_receipt.status==3&&duke_xbox_resource_receipt.kind==2&&
            duke_xbox_resource_receipt.completed==9&&duke_xbox_resource_receipt.scratch_virtual==0&&
            duke_xbox_resource_receipt.scratch_bytes==4096&&
            duke_xbox_resource_receipt.free_released==duke_xbox_resource_receipt.free_uploaded)) return false;
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST_MIPMAP_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glViewport(0,0,640,480);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
    port_xbox_gl1_vertex(3,GL_FLOAT,sizeof(vertex_t),verts[0].xyz);
    port_xbox_gl1_texcoord(2,GL_FLOAT,sizeof(vertex_t),verts[0].uv);
    port_xbox_gl1_enable_client(GL_VERTEX_ARRAY);
    port_xbox_gl1_enable_client(GL_TEXTURE_COORD_ARRAY);
    port_xbox_gl1_arrays(GL_TRIANGLE_FAN,0,4);
    port_xbox_gl1_arrays(GL_TRIANGLE_FAN,4,4);
    uint32_t c0=color(180,280),c1=color(372,240);
    duke_gl_resource_smoke.pixel0=c0;duke_gl_resource_smoke.pixel1=c1;
    if (!ck((c0&0xffffffu)==0x0080ffu&&(c1&0xffffffu)==0x0080ffu)) return false;
    duke_gl_resource_smoke.draw_arena=duke_xbox_resource_receipt.staging_live;
    duke_gl_resource_smoke.draw_peak=duke_xbox_resource_receipt.staging_peak;
    duke_gl_resource_smoke.draw_allocs=duke_xbox_resource_receipt.staging_allocations;
    if (!ck(duke_gl_resource_smoke.draw_arena&&duke_gl_resource_smoke.draw_allocs==1)) return false;
    uint32_t before_delete=port_xbox_gl1_free_pages();
    port_xbox_gl1_delete(1,&texture);
    duke_gl_resource_smoke.gpu_free_after=port_xbox_gl1_free_pages();
    duke_gl_resource_smoke.texture_deleted=1;
    if (!ck(duke_gl_resource_smoke.gpu_free_after>before_delete)) return false;
    port_xbox_gl1_buffer_t frame;
    if (!ck(port_xbox_gl1_backbuffer(&frame))) return false;
    duke_gl_resource_smoke.framebuffer=frame.address;duke_gl_resource_smoke.width=frame.width;
    duke_gl_resource_smoke.height=frame.height;duke_gl_resource_smoke.pitch=frame.pitch;
    return ck(port_xbox_gl1_present(true));
}
int main() {
    bool pass=run();
    duke_gl_resource_smoke.status=pass?1:2;
    duke_gl_resource_smoke.hold=pass?0:duke_gl_resource_smoke.checks+1;
    __sync_synchronize();duke_gl_resource_smoke.sequence=1;
    for (;;) Sleep(1000);
}
