// Real fixed-function NV2A array/texture diagnostic; no game or owner data.
#include <windows.h>
#include <hal/video.h>
#include <hal/debug.h>
#include <pbkit/pbkit.h>
#include <pbgl.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdint.h>
#include <string.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"

struct receipt_t {
    uint32_t magic[4], version, size, sequence, status, checks, hold;
    int32_t init_result;
    uint32_t gl_error, texture_units, max_texture, buffer, width, height, pitch;
    uint32_t pixel_left, pixel_right, pixel_gap, vbl_before, vbl_after;
    uint32_t array_bytes;
};
static_assert(sizeof(receipt_t) == 96, "receipt layout");
extern "C" {
alignas(16) volatile receipt_t duke_pbgl_receipt = {
    {0x454b5544, 0x4c474250, 0x314d4b53, 0x54504352},
    1, sizeof(receipt_t), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
}
static unsigned checks;
static uint32_t packed_rgba(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static bool step(bool ok)
{
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) duke_pbgl_receipt.gl_error = error;
    if (!ok || error != GL_NO_ERROR) return false;
    ++checks;
    return true;
}
struct vertex {
    float x, y, z;
    float u, v;
    unsigned char rgba[4];
};
static_assert(sizeof(vertex) == 24, "array stride");
#define V(X,Y,U,VV) { (X), (Y), 0.f, (U), (VV), {255,255,255,255} }
static const vertex vertices[] = {
    V(80,100,0,0), V(280,100,1,0), V(280,380,1,1),
    V(80,100,0,0), V(280,380,1,1), V(80,380,0,1),
    V(360,100,0,0), V(560,100,1,0), V(560,380,1,1), V(360,380,0,1)
};
#undef V
static const GLushort indices[] = {6,7,8,6,8,9};
static const unsigned char red[16] = {255,0,0,255,255,0,0,255,255,0,0,255,255,0,0,255};
static const unsigned char blue[16] = {0,0,255,255,0,0,255,255,0,0,255,255,0,0,255,255};
static const unsigned char green[16] = {0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255};

static void texture(GLuint id, const unsigned char *rgba)
{
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

static bool exercise()
{
    if (!port_xbox_system_start()) return false;
    ++checks;
    bool ok = port_xbox_gl1_open(640, 480);
    duke_pbgl_receipt.init_result = port_xbox_gl1_init_result();
    if (!ok) return false;
    ++checks;

    GLint units = 0, maxsize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_UNITS, &units);
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxsize);
    duke_pbgl_receipt.texture_units = units > 0 ? (uint32_t)units : 0;
    duke_pbgl_receipt.max_texture = maxsize > 0 ? (uint32_t)maxsize : 0;
    if (!step(units >= 1 && maxsize >= 2 && glGetString(GL_VERSION))) return false;

    vertex *native = (vertex *)pbgl_alloc(sizeof(vertices));
    if (!native) return false;
    memcpy(native, vertices, sizeof(vertices));
    duke_pbgl_receipt.array_bytes = sizeof(vertices);
    ++checks;

    glViewport(0, 0, 640, 480);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 640, 0, 480, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glClearColor(0.f, 0.f, 1.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!step(true)) return false;

    GLuint textures[2] = {0, 0};
    glGenTextures(2, textures);
    if (!step(textures[0] && textures[1] && textures[0] != textures[1])) return false;
    texture(textures[0], red);
    texture(textures[1], blue);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 2, 2, GL_RGBA, GL_UNSIGNED_BYTE, green);
    if (!step(true)) return false;

    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, sizeof(vertex), &native->x);
    glTexCoordPointer(2, GL_FLOAT, sizeof(vertex), &native->u);
    glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(vertex), native->rgba);
    glBindTexture(GL_TEXTURE_2D, textures[0]);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    if (!step(true)) return false;
    glBindTexture(GL_TEXTURE_2D, textures[1]);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, indices);
    glFinish();
    if (!step(true)) return false;

    unsigned char a[4], b[4], c[4];
    glReadPixels(180, 240, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, a);
    glReadPixels(460, 240, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, b);
    glReadPixels(320, 240, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, c);
    duke_pbgl_receipt.pixel_left = packed_rgba(a);
    duke_pbgl_receipt.pixel_right = packed_rgba(b);
    duke_pbgl_receipt.pixel_gap = packed_rgba(c);
    // RGB exact; preserve actual alpha byte, do not invent it.
    if (!step(a[0] == 255 && a[1] == 0 && a[2] == 0 &&
              b[0] == 0 && b[1] == 255 && b[2] == 0 &&
              c[0] == 0 && c[1] == 0 && c[2] == 255)) return false;
    port_xbox_gl1_buffer_t frame;
    if (!port_xbox_gl1_backbuffer(&frame)) return false;
    duke_pbgl_receipt.buffer = frame.address;
    duke_pbgl_receipt.width = frame.width;
    duke_pbgl_receipt.height = frame.height;
    duke_pbgl_receipt.pitch = frame.pitch;
    ++checks;
    duke_pbgl_receipt.vbl_before = pb_get_vbl_counter();
    ok = port_xbox_gl1_present(true);
    duke_pbgl_receipt.vbl_after = pb_get_vbl_counter();
    if (!step(ok)) return false;
    // Keep actual rendered allocation/context for screenshot. No game claim.
    return true;
}

int main()
{
    bool pass = exercise();
    duke_pbgl_receipt.checks = checks;
    duke_pbgl_receipt.hold = pass ? 0 : checks + 1;
    duke_pbgl_receipt.status = pass ? 1 : 2;
    __atomic_store_n(&duke_pbgl_receipt.sequence, 1u, __ATOMIC_RELEASE);
    while (true) Sleep(1000);
}
