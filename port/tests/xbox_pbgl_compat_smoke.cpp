// Actual native wrapper test: ordinary stack/interleaved client arrays and
// source byte pixel formats. All art is synthetic solid color geometry.
#include <windows.h>
#include <pbkit/pbkit.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <hal/debug.h>
#include <stdint.h>
#include <string.h>
#include "xbox_pbgl_display.h"
#include "xbox_pbgl_compat.h"
#include "xbox_system.h"

struct receipt_t {
    uint32_t magic[4], version, size, sequence, status, checks, hold;
    uint32_t buffer, width, height, pitch, error, init_result;
    uint32_t colors[6], expected[6], stage, array_bytes, mode_count, reserved;
};
static_assert(sizeof(receipt_t)==128,"receipt layout");
extern "C" {
alignas(16) volatile receipt_t duke_pbgl_compat_receipt={
    {0x454b5544,0x4c474250,0x32504d43,0x54504352},2,128,0,0,0,0,
    0,0,0,0,0,0,{}, {},0,0,0,0
};
}
struct vertex_t { float xyz[3], uv[2]; unsigned char rgba[4]; };
static_assert(sizeof(vertex_t)==24,"ordinary client layout");
static bool check(bool condition) {
    GLenum e=glGetError();
    duke_pbgl_compat_receipt.error=e;
    if (!condition || e) return false;
    duke_pbgl_compat_receipt.checks++;
    return true;
}
static void vertex(vertex_t *v,float x,float y,float u,float t) {
    v->xyz[0]=x; v->xyz[1]=y; v->xyz[2]=0.f;
    v->uv[0]=u; v->uv[1]=t;
    memset(v->rgba,255,4);
}
static void quad(vertex_t *v, unsigned i) {
    float x=20.f+i*100.f, z=x+80.f;
    vertex(v+0,x,100.f,0.f,0.f); vertex(v+1,z,100.f,1.f,0.f);
    vertex(v+2,z,380.f,1.f,1.f); vertex(v+3,x,380.f,0.f,1.f);
}
static void image(GLuint id,GLint internal,GLenum source,const unsigned char *data) {
    port_xbox_gl1_bind(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    port_xbox_gl1_image(GL_TEXTURE_2D,0,internal,2,2,0,source,GL_UNSIGNED_BYTE,data);
}
static bool run() {
    if (!port_xbox_system_start()) return false;
    duke_pbgl_compat_receipt.checks++;
    void *cursor=nullptr;
    port_xbox_gl1_mode_t mode;
    bool supported=false;
    while (port_xbox_gl1_mode_next(&mode,&cursor)) {
        ++duke_pbgl_compat_receipt.mode_count;
        supported|=mode.width==640&&mode.height==480;
    }
    if (!supported) return false;
    duke_pbgl_compat_receipt.checks++;
    bool opened=port_xbox_gl1_open(640,480);
    duke_pbgl_compat_receipt.init_result=port_xbox_gl1_init_result();
    if (!opened) return false;
    duke_pbgl_compat_receipt.checks++;
    port_xbox_gl1_reset_clients();
    glViewport(0,0,640,480);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(0,640,0,480,-1,1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glClearColor(0.f,0.f,0.f,1.f); glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_TEXTURE_2D); glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    if (!check(true)) return false;
    vertex_t vertices[24];
    for (unsigned i=0;i<6;++i) quad(vertices+i*4,i);
    duke_pbgl_compat_receipt.array_bytes=sizeof(vertices);
    port_xbox_gl1_enable_client(GL_VERTEX_ARRAY);
    port_xbox_gl1_enable_client(GL_TEXTURE_COORD_ARRAY);
    port_xbox_gl1_enable_client(GL_COLOR_ARRAY);
    port_xbox_gl1_vertex(3,GL_FLOAT,sizeof(vertex_t),vertices[0].xyz);
    port_xbox_gl1_texcoord(2,GL_FLOAT,sizeof(vertex_t),vertices[0].uv);
    port_xbox_gl1_color(4,GL_UNSIGNED_BYTE,sizeof(vertex_t),vertices[0].rgba);
    GLuint textures[6]={};
    glGenTextures(6,textures);
    if (!check(textures[0]!=0&&textures[5]!=0)) return false;
    static const unsigned char bgr_red[12]={0,0,255,0,0,255,0,0,255,0,0,255};
    static const unsigned char bgra_green[16]={0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255};
    static const unsigned char rgb_blue[12]={0,0,255,0,0,255,0,0,255,0,0,255};
    static const unsigned char bgra_yellow[16]={0,255,255,255,0,255,255,255,0,255,255,255,0,255,255,255};
    static const unsigned char rgba_magenta[16]={255,0,255,255,255,0,255,255,255,0,255,255,255,0,255,255};
    static const unsigned char rgb_cyan[12]={0,255,255,0,255,255,0,255,255,0,255,255};
    const GLint formats[6]={GL_RGB8,GL_RGBA8,GL_RGB5,GL_RGBA4,GL_RGB5_A1,GL_RGBA8};
    const GLenum external[6]={GL_BGR,GL_BGRA,GL_RGB,GL_BGRA,GL_RGBA,GL_RGB};
    const unsigned char *const input[6]={bgr_red,bgra_green,rgb_blue,bgra_yellow,rgba_magenta,rgb_cyan};
    const uint32_t expected[6]={0x0000ff,0x00ff00,0xff0000,0x00ffff,0xff00ff,0xffff00};
    for (unsigned i=0;i<6;++i) {
        duke_pbgl_compat_receipt.stage=i+1;
        duke_pbgl_compat_receipt.expected[i]=expected[i];
        image(textures[i],formats[i],external[i],input[i]);
        if (i==1) {
            // Genuine BGRA conversion on the source's changed texture path.
            port_xbox_gl1_subimage(GL_TEXTURE_2D,0,0,0,2,2,GL_BGRA,GL_UNSIGNED_BYTE,bgra_green);
        }
        if (i==3) {
            // Genuine low-depth native-packed subimage path.
            port_xbox_gl1_subimage(GL_TEXTURE_2D,0,0,0,2,2,GL_BGRA,GL_UNSIGNED_BYTE,bgra_yellow);
        }
        if (!check(true)) return false;
        if (i&1) {
            GLushort indices[6]={(GLushort)(i*4),(GLushort)(i*4+1),(GLushort)(i*4+2),
                (GLushort)(i*4),(GLushort)(i*4+2),(GLushort)(i*4+3)};
            port_xbox_gl1_elements(GL_TRIANGLES,6,GL_UNSIGNED_SHORT,indices);
        } else {
            port_xbox_gl1_arrays(GL_TRIANGLE_FAN,(GLint)(i*4),4);
        }
        if (!check(true)) return false;
    }
    for (unsigned i=0;i<6;++i) {
        unsigned char p[4]={};
        port_xbox_gl1_read(60+i*100,240,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
        uint32_t color=(uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
        duke_pbgl_compat_receipt.colors[i]=color;
        if (!check((color&0xffffffu)==expected[i])) return false;
    }
    port_xbox_gl1_buffer_t buf;
    if (!port_xbox_gl1_backbuffer(&buf)) return false;
    duke_pbgl_compat_receipt.buffer=buf.address; duke_pbgl_compat_receipt.width=buf.width;
    duke_pbgl_compat_receipt.height=buf.height; duke_pbgl_compat_receipt.pitch=buf.pitch;
    duke_pbgl_compat_receipt.checks++;
    if (!check(port_xbox_gl1_present(true))) return false;
    return true;
}
int main() {
    bool pass=run();
    duke_pbgl_compat_receipt.status=pass?1:2;
    duke_pbgl_compat_receipt.hold=pass?0:duke_pbgl_compat_receipt.checks+1;
    __sync_synchronize();
    duke_pbgl_compat_receipt.sequence=1;
    for (;;) Sleep(1000);
}
