// Ordinary CPU vertex/texture memory must not be interpreted as NV2A addresses.
// PBGL requires contiguous client arrays and doesn't convert BGR or RGB5 pixels.
#include "xbox_pbgl_compat.h"
#include "xbox_runtime_receipts.h"
#define GL_GLEXT_PROTOTYPES
#include <GL/glext.h>
#include <pbgl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

namespace {
struct array_t { const unsigned char *p; unsigned stride, bytes; bool enabled; };
array_t arrays[7]; // vertex, normal, color, four texture coordinates
unsigned client_unit, server_unit;
unsigned char *arena;
size_t arena_size;
GLuint bound[4];
struct texture_t { GLuint name; GLint internal; texture_t *next; };
texture_t *textures;
[[noreturn]] void hold(const char *why) {
    printf("DukeMP Xbox GL1 hold: %s\n", why);
    abort();
    __builtin_unreachable();
}
void checked(const char *why) {
    if (glGetError() != GL_NO_ERROR) hold(why);
}
unsigned array_index(GLenum type) {
    switch (type) {
    case GL_VERTEX_ARRAY: return 0;
    case GL_NORMAL_ARRAY: return 1;
    case GL_COLOR_ARRAY: return 2;
    case GL_TEXTURE_COORD_ARRAY: return 3 + client_unit;
    default: hold("unsupported source client array");
    }
}
void set(unsigned i, unsigned bytes, GLsizei stride, const void *p) {
    if (stride < 0 || (stride && (unsigned)stride < bytes) || stride > 65536)
        hold("unsupported client stride");
    arrays[i].p = (const unsigned char *)p;
    arrays[i].stride = stride ? (unsigned)stride : bytes;
    arrays[i].bytes = bytes;
}
void stage(unsigned first, unsigned count) {
    if (!count || count > 65536 || first > 65536 - count || !arrays[0].enabled)
        hold("source draw vertex extent");
    size_t offsets[7], bytes = 0;
    for (unsigned i = 0; i < 7; ++i) {
        offsets[i] = bytes;
        if (!arrays[i].enabled) continue;
        const array_t &a = arrays[i];
        if (!a.p || !a.bytes || !a.stride ||
            (size_t)(first + count - 1) > (SIZE_MAX - a.bytes) / a.stride ||
            (uintptr_t)a.p > UINTPTR_MAX - ((size_t)(first + count - 1) * a.stride + a.bytes))
            hold("invalid source client extent");
        bytes += ((size_t)count * a.bytes + 15) & ~(size_t)15;
    }
    // The engine reuses CPU arrays after each draw; don't overwrite storage
    // while its prior draw is still owned by the GPU.
    glFinish();
    checked("prior draw completion");
    if (bytes > arena_size) {
        if (arena) pbgl_free(arena);
        arena = (unsigned char *)pbgl_alloc(bytes);
        if (!arena) hold("contiguous vertex allocation");
        arena_size = bytes;
    }
    for (unsigned i = 0; i < 7; ++i) {
        const array_t &a = arrays[i];
        if (!a.enabled) continue;
        unsigned char *dst = arena + offsets[i];
        const unsigned char *src = a.p + (size_t)first * a.stride;
        if (a.stride == a.bytes) memcpy(dst, src, (size_t)count * a.bytes);
        else for (unsigned j = 0; j < count; ++j)
            memcpy(dst + (size_t)j * a.bytes, src + (size_t)j * a.stride, a.bytes);
        // Pinned PBGL forwards stride literally to NV2A; GL's zero
        // stride convention must become the real packed byte stride.
        switch (i) {
        case 0: glVertexPointer(3, GL_FLOAT, 12, dst); break;
        case 1: glNormalPointer(GL_FLOAT, 12, dst); break;
        case 2: glColorPointer(4, GL_UNSIGNED_BYTE, 4, dst); break;
        default:
            glClientActiveTexture(GL_TEXTURE0 + i - 3);
            glTexCoordPointer(2, GL_FLOAT, 8, dst);
            break;
        }
    }
    glClientActiveTexture(GL_TEXTURE0 + client_unit);
    checked("binding actual staged client arrays");
}
texture_t *find(GLuint id) {
    for (texture_t *t = textures; t; t = t->next)
        if (t->name == id) return t;
    return nullptr;
}
texture_t *record(GLuint id) {
    if (!id) hold("source texture name zero");
    texture_t *t = find(id);
    if (!t) {
        t = (texture_t *)malloc(sizeof(*t));
        if (!t) hold("texture metadata allocation");
        *t = {id, 0, textures};
        textures = t;
    }
    return t;
}
void forget(GLuint id) {
    texture_t **t = &textures;
    while (*t && (*t)->name != id) t = &(*t)->next;
    if (*t) { texture_t *old = *t; *t = old->next; free(old); }
}
bool power2(GLsizei x) { return x > 0 && x <= 4096 && !(x & (x - 1)); }
struct pixels_t { const void *ptr; void *owned; GLenum type; };
pixels_t convert(GLint internal, GLsizei w, GLsizei h, GLenum fmt, GLenum type, const void *data) {
    if (type != GL_UNSIGNED_BYTE || !data || w <= 0 || h <= 0 || w > 4096 || h > 4096)
        hold("unsupported source texture extent/type");
    bool bgr = fmt == GL_BGR || fmt == GL_BGRA;
    unsigned components = (fmt == GL_RGB || fmt == GL_BGR) ? 3 :
                          (fmt == GL_RGBA || fmt == GL_BGRA) ? 4 : 0;
    if (!components) hold("unsupported source pixel format");
    bool deep = internal == GL_RGB8 || internal == GL_RGBA8;
    bool rgba4 = internal == GL_RGBA4;
    bool rgb5 = internal == GL_RGB5;
    if (!deep && !rgba4 && !rgb5 && internal != GL_RGB5_A1)
        hold("unsupported source internal texture format");
    if (deep && internal == GL_RGBA8 && fmt == GL_RGBA)
        return {data, nullptr, GL_UNSIGNED_BYTE};
    const size_t n = (size_t)w * h;
    unsigned char *out = (unsigned char *)malloc(n * (deep ? 4 : 2));
    if (!out) hold("texture conversion allocation");
    const unsigned char *src = (const unsigned char *)data;
    for (size_t i = 0; i < n; ++i, src += components) {
        unsigned r = src[bgr ? 2 : 0], g = src[1], b = src[bgr ? 0 : 2];
        unsigned a = components == 4 ? src[3] : 255;
        if (deep) {
            out[i*4] = r; out[i*4+1] = g; out[i*4+2] = b;
            out[i*4+3] = internal == GL_RGB8 ? 255 : a;
        } else {
            // PBGL's pinned raw 16-bit path copies native A4R4G4B4 or
            // A1R5G5B5 words unchanged; convert directly to that layout.
            unsigned packed = rgba4 ? ((a >> 4) << 12) | ((r >> 4) << 8) |
                                      ((g >> 4) << 4) | (b >> 4)
                                    : ((rgb5 ? 1 : a >> 7) << 15) | ((r >> 3) << 10) |
                                      ((g >> 3) << 5) | (b >> 3);
            out[i*2] = (unsigned char)packed;
            out[i*2+1] = (unsigned char)(packed >> 8);
        }
    }
    return {out, out, (GLenum)(deep ? GL_UNSIGNED_BYTE : rgba4 ? GL_UNSIGNED_SHORT_4_4_4_4 : GL_UNSIGNED_SHORT_5_5_5_1)};
}
}
void port_xbox_gl1_reset_clients() {
    memset(arrays, 0, sizeof(arrays));
    memset(bound, 0, sizeof(bound));
    client_unit = server_unit = 0;
}
void port_xbox_gl1_release_clients() {
    glFinish();
    if (arena) pbgl_free(arena);
    arena = nullptr; arena_size = 0;
    while (textures) forget(textures->name);
    port_xbox_gl1_reset_clients();
}
void port_xbox_gl1_vertex(GLint n, GLenum t, GLsizei s, const GLvoid *p) {
    if (n != 3 || t != GL_FLOAT) hold("vertex format"); set(0,12,s,p);
}
void port_xbox_gl1_normal(GLenum t, GLsizei s, const GLvoid *p) {
    if (t != GL_FLOAT) hold("normal format"); set(1,12,s,p);
}
void port_xbox_gl1_color(GLint n, GLenum t, GLsizei s, const GLvoid *p) {
    if (n != 4 || t != GL_UNSIGNED_BYTE) hold("color format"); set(2,4,s,p);
}
void port_xbox_gl1_texcoord(GLint n, GLenum t, GLsizei s, const GLvoid *p) {
    if (n != 2 || t != GL_FLOAT) hold("texcoord format"); set(3+client_unit,8,s,p);
}
void port_xbox_gl1_client_active(GLenum u) {
    if (u < GL_TEXTURE0 || u >= GL_TEXTURE0 + 4) hold("client texture unit");
    glClientActiveTexture(u); checked("client texture unit"); client_unit = u - GL_TEXTURE0;
}
void port_xbox_gl1_enable_client(GLenum a) {
    glEnableClientState(a); checked("enable client array"); arrays[array_index(a)].enabled = true;
}
void port_xbox_gl1_disable_client(GLenum a) {
    glDisableClientState(a); checked("disable client array"); arrays[array_index(a)].enabled = false;
}
void port_xbox_gl1_arrays(GLenum m, GLint first, GLsizei n) {
    if (!n) return; // standard zero-count draw
    if (first < 0 || n < 0) hold("array range");
    stage((unsigned)first, (unsigned)n);
    glDrawArrays(m,0,n); checked("array draw");
    port_xbox_gl1_note_draw((unsigned)n,false);
}
void port_xbox_gl1_elements(GLenum m, GLsizei n, GLenum t, const GLvoid *p) {
    if (!n) return;
    if (n < 0 || n > 262144 || t != GL_UNSIGNED_SHORT || !p) hold("indexed draw extent/type");
    unsigned last = 0;
    const unsigned char *src = (const unsigned char *)p;
    for (GLsizei i=0; i<n; ++i) {
        unsigned index = src[i*2] | ((unsigned)src[i*2+1]<<8);
        if (index > last) last = index;
    }
    stage(0,last+1);
    // Pinned PBGL synchronously copies these indices into its push buffer.
    glDrawElements(m,n,t,p); checked("indexed draw");
    port_xbox_gl1_note_draw((unsigned)n,true);
}
void port_xbox_gl1_active(GLenum u) {
    if (u < GL_TEXTURE0 || u >= GL_TEXTURE0 + 4) hold("texture unit");
    glActiveTexture(u); checked("texture unit"); server_unit = u - GL_TEXTURE0;
}
void port_xbox_gl1_bind(GLenum t, GLuint id) {
    if (t != GL_TEXTURE_2D) hold("texture target");
    glBindTexture(t,id); checked("texture bind"); bound[server_unit]=id;
}
void port_xbox_gl1_delete(GLsizei n, const GLuint *names) {
    if (n < 0 || (n && !names)) hold("delete texture extent");
    if (!n) return;
    glFinish(); checked("texture completion");
    glDeleteTextures(n,names); checked("texture deletion");
    for (GLsizei i=0; i<n; ++i) {
        forget(names[i]);
        for (unsigned u=0;u<4;++u) if (bound[u]==names[i]) bound[u]=0;
    }
}
void port_xbox_gl1_image(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h,
                        GLint border, GLenum fmt, GLenum type, const GLvoid *data) {
    if (target != GL_TEXTURE_2D || level < 0 || level >= 12 || border ||
        !power2(w) || !power2(h)) hold("unsupported texture dimensions/mip");
    texture_t *t = record(bound[server_unit]);
    if (level && t->internal != internal) hold("mipmap internal format");
    glFinish(); checked("prior texture use");
    pixels_t pixels=convert(internal,w,h,fmt,type,data);
    glTexImage2D(target,level,internal,w,h,border,GL_RGBA,pixels.type,pixels.ptr);
    free(pixels.owned);
    checked("texture upload");
    port_xbox_gl1_note_texture(false);
    t->internal=internal;
}
void port_xbox_gl1_subimage(GLenum target, GLint level, GLint x, GLint y, GLsizei w,
                           GLsizei h, GLenum fmt, GLenum type, const GLvoid *data) {
    if (target != GL_TEXTURE_2D || level < 0 || x < 0 || y < 0 || w < 0 || h < 0 ||
        x > 4096 || y > 4096 || w > 4096-x || h > 4096-y) hold("subimage extent");
    if (!w || !h) return;
    texture_t *t=find(bound[server_unit]);
    if (!t || !t->internal) hold("unowned subimage texture");
    glFinish(); checked("prior subimage use");
    pixels_t pixels=convert(t->internal,w,h,fmt,type,data);
    glTexSubImage2D(target,level,x,y,w,h,GL_RGBA,pixels.type,pixels.ptr);
    free(pixels.owned);
    checked("subimage upload");
    port_xbox_gl1_note_texture(true);
}
void port_xbox_gl1_read(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, GLvoid *data) {
    glFinish(); checked("draw completion before read");
    glReadPixels(x,y,w,h,fmt,type,data); checked("pixel readback");
}
