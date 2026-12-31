// Xbox-only original GL renderer platform edges. Host uses its existing
// modern renderer; these functions replace only units selected by units-xbox.

// unit: src/gl/gl_read.cpp
// replaces: extern "C" __declspec(dllexport) bool gl_read(gl_device_t *device, const char *file_name)
#include "xbox_pbgl_display.h"
#include "xbox_pbgl_compat.h"
#include <GL/glext.h>
extern "C" __declspec(dllexport) bool gl_read(gl_device_t *device, const char *)
{
    if (!device) return false;
    // Only real entry points used by the original renderer. Unsupported
    // optional extensions remain null, so its capability checks disable them.
    memset(&device->gl, 0, sizeof(device->gl));
    gl_funcs_t &g = device->gl;
#define BIND(NAME) g.NAME = ::NAME
    BIND(glAlphaFunc); BIND(glBlendFunc); BIND(glClear); BIND(glClearColor);
    BIND(glColor4ubv); BIND(glCullFace); BIND(glDepthFunc); BIND(glDepthMask);
    BIND(glDepthRange); BIND(glDisable); BIND(glEnable); BIND(glFinish);
    BIND(glFogf); BIND(glFogfv); BIND(glFogi); BIND(glFrontFace); BIND(glFrustum);
    BIND(glGenTextures); BIND(glGetIntegerv); BIND(glGetString); BIND(glHint);
    BIND(glLoadIdentity); BIND(glLoadMatrixf); BIND(glMatrixMode); BIND(glOrtho);
    BIND(glPixelStorei); BIND(glPolygonMode); BIND(glPolygonOffset); BIND(glShadeModel);
    BIND(glTexEnvf); BIND(glTexEnvi); BIND(glTexGenfv); BIND(glTexGeni);
    BIND(glTexParameteri); BIND(glViewport);
#undef BIND
    g.glBindTexture = port_xbox_gl1_bind;
    g.glColorPointer = port_xbox_gl1_color;
    g.glDeleteTextures = port_xbox_gl1_delete;
    g.glDisableClientState = port_xbox_gl1_disable_client;
    g.glDrawArrays = port_xbox_gl1_arrays;
    g.glDrawElements = port_xbox_gl1_elements;
    g.glEnableClientState = port_xbox_gl1_enable_client;
    g.glNormalPointer = port_xbox_gl1_normal;
    g.glReadPixels = port_xbox_gl1_read;
    g.glTexCoordPointer = port_xbox_gl1_texcoord;
    g.glTexImage2D = port_xbox_gl1_image;
    g.glTexSubImage2D = port_xbox_gl1_subimage;
    g.glVertexPointer = port_xbox_gl1_vertex;
    g.glActiveTextureARB = port_xbox_gl1_active;
    g.glClientActiveTextureARB = port_xbox_gl1_client_active;
    return true;
}

// unit: src/gl/gl_read.cpp
// replaces: bool gl_free()
bool gl_free()
{
    if (port_xbox_gl1_live()) {
#if defined(DUKEMP_XBOX_DUAL_COLOR_DIAG)
        if (!port_xbox_gl1_dual_can_close()) return false;
#endif
        port_xbox_gl1_release_clients();
        port_xbox_gl1_close();
    }
    return !port_xbox_gl1_live();
}

// unit: src/gl/gl.cpp
// replaces: bool gl_set_gamma(cvar_t *cvar, const char *value)
#include "xbox_pbgl_display.h"
#include "xbox_pbgl_compat.h"
#include <GL/glext.h>
bool gl_set_gamma(cvar_t *, const char *)
{
    // Native SDK cannot read/restore the previous hardware gamma ramp.
    // Do not report unsupported desktop gamma correction as successful.
    return false;
}

// unit: src/gl/gl.cpp
// replaces: bool gl_set_sync(cvar_t *cvar, const char *value)
bool gl_set_sync(cvar_t *, const char *)
{
    // A source configuration change is applied by actual native present.
    return true;
}

// unit: src/gl/gl.cpp
// replaces: bool gl_device_t::detect()
bool gl_device_t::detect()
{
    void *cursor = 0;
    port_xbox_gl1_mode_t mode;
    if (!port_xbox_gl1_mode_next(&mode, &cursor)) return false;
    r_renderer_t *renderer = renderer_alloc();
    if (!renderer) return false;
    if (!gl_read(this, "PBGL")) { delete renderer; return false; }
    renderer_insert(renderer);
    strcpy(renderer->name, "default");
    strcpy(renderer->driver, "PBGL");
    renderer->can_render_windowed = false;
    do {
        // Pinned PBGL's native depth format is 24+8. No desktop window.
        renderer->add_mode(mode.width, mode.height, 32, 24, 8, 0, mode.refresh, 0);
    } while (port_xbox_gl1_mode_next(&mode, &cursor));
    return renderer->mode_count > 0;
}

// unit: src/gl/gl.cpp
// replaces: void gl_device_t::mode_shutdown()
void gl_device_t::mode_shutdown()
{
    // The source's resource release must precede destruction of the actual GL
    // context on Xbox; textures are still owned by the renderer until then.
#if defined(DUKEMP_XBOX_DUAL_COLOR_DIAG)
    if (port_xbox_gl1_live() && !port_xbox_gl1_dual_can_close()) {
        error("<gl> actual dual-color close admission refused");
        abort();
    }
#endif
    r_device_t::mode_shutdown();
    if (port_xbox_gl1_live()) {
        gl.glBindTexture(GL_TEXTURE_2D, 0);
        unlock_arrays();
        port_xbox_gl1_release_clients();
        port_xbox_gl1_close();
    }
#if defined(DUKEMP_XBOX_DUAL_COLOR_DIAG)
    if (port_xbox_gl1_live()) {
        error("<gl> actual dual-color close retained owner");
        abort();
    }
#endif
    if (state != HS_shutdown) {
        hw_context_t new_context = *hw_get_context();
        new_context.window = 0;
        state = HS_shutdown;
        hw_set_new_context(&new_context);
    }
    device_valid = true;
}

// unit: src/gl/gl.cpp
// replaces: bool gl_device_t::mode_init(bool windowed, bool keep_window)
bool gl_device_t::mode_init(bool windowed, bool keep_window)
{
    r_renderer_t *renderer = current_renderer;
    if (!renderer || !renderer->current_mode || windowed || port_xbox_gl1_live())
        return false;
    r_mode_t *mode = renderer->current_mode;
    if (!port_xbox_gl1_open(mode->x_res, mode->y_res)) {
        error("<gl> actual PBGL initialization failed (%d)", port_xbox_gl1_init_result());
        return false;
    }
    port_xbox_gl1_reset_clients();
    renderer->is_windowed = false;
    renderer->use_gdi = false;
    renderer->gamma_altered = false;
    // The original marks this renderer stopped around the context handoff:
    // hw_set_new_context suspends all running devices and must not recursively
    // tear down the just-opened real GL allocation.
    state = HS_stopped;
    hw_context_t new_context = *hw_get_context();
    if (!keep_window) new_context.window = core_create_context_gwindow();
    if (!new_context.window) {
#if defined(DUKEMP_XBOX_DUAL_COLOR_DIAG)
        if (!port_xbox_gl1_dual_can_close()) {
            error("<gl> actual dual-color close admission refused");
            abort();
        }
#endif
        port_xbox_gl1_release_clients();
        port_xbox_gl1_close();
#if defined(DUKEMP_XBOX_DUAL_COLOR_DIAG)
        if (port_xbox_gl1_live()) {
            error("<gl> actual dual-color close retained owner");
            abort();
        }
#endif
        return false;
    }
    hw_set_new_context(&new_context);
    state = HS_running;
    rend_set_window_pos(0, 0, mode->x_res, mode->y_res);
    // Native PBGL has selected its actual back buffer. Retain the original
    // fixed-function initialization sequence and renderer state.
    gl.glAlphaFunc(GL_GEQUAL, 0.0f);
    gl.glDepthFunc(GL_LEQUAL);
    gl.glShadeModel(GL_SMOOTH);
    gl.glEnable(GL_DEPTH_TEST);
    gl.glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl.glEnable(GL_TEXTURE_2D);
    gl.glEnable(GL_DITHER);
    gl.glHint(GL_FOG_HINT, GL_NICEST);
    gl.glFrontFace(GL_CW);
    gl.glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    gl.glMatrixMode(GL_MODELVIEW);
    gl.glLoadIdentity();
    gl.glDisable(GL_CULL_FACE);
    memset(&reg.current, 0, sizeof(reg.current));
    reset_state(&reg.current);
    gl.glGetIntegerv(GL_MAX_TEXTURE_SIZE, (GLint *)&renderer->max_texture_size);
    // The pinned backend's physical limit may exceed its complete mip
    // table. Retain the original source's own mip skip at the actual
    // complete-chain-compatible limit.
    message("<gl> native physical max texture %d", renderer->max_texture_size);
    if (renderer->max_texture_size > port_xbox_gl1_complete_mip_limit())
        renderer->max_texture_size = port_xbox_gl1_complete_mip_limit();
    gl_hw.ptr((const char *)gl.glGetString(GL_RENDERER));
    gl_vendor.ptr((const char *)gl.glGetString(GL_VENDOR));
    gl_version.ptr((const char *)gl.glGetString(GL_VERSION));
    extensions_init();
    gl_sync.user = this;
    gl_gamma.read_only = true;
    gl_wireframe.user = this;
    device_valid = true;
    if (glGetError() != GL_NO_ERROR || !r_device_t::mode_init(false, keep_window)) {
        mode_shutdown();
        return false;
    }
    gl.glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    swap_buffers();
    message("<gl> native PBGL mode init finished");
    return true;
}

// unit: src/gl/gl.cpp
// replaces: void gl_device_t::extensions_init()
void gl_device_t::extensions_init()
{
    // Use actual backend strings and queried hardware limit. The original
    // renderer's optional features are selected from these supported features.
    const char *extensions = (const char *)gl.glGetString(GL_EXTENSIONS);
    gl_extensions.ptr(extensions ? extensions : "");
    gl.glGetIntegerv(GL_MAX_TEXTURE_UNITS_ARB, (GLint *)&tmu_count);
    if (tmu_count < 1 || tmu_count > 4 || !extensions ||
        !strstr(extensions, "GL_ARB_multitexture")) {
        error("<gl> native PBGL multitexture contract not available");
        abort();
    }
    // Keep its real four texture-unit functions; no WGL handle or resolver.
    // PBGL genuinely supports clamp-to-edge, but doesn't implement the
    // optional CVA/range draw, SGIS generation, compression or LOD bias
    // entry points. Do not advertise them.
    gl_ext_edge_clamp.ptr("1");
    gl_cva.ptr("0");
    gl_automip.ptr("0");
    gl_compress.ptr("0");
    gl_compress_s3tc.ptr("0");
    gl_range_elements.ptr("0");
    gl_lod_bias.ptr("0");
    if (!strstr(extensions, "GL_EXT_texture_env_add")) gl_ext_env_add.ptr("0");
    message("<gl> native PBGL %d texture units, max texture %d", tmu_count,
            current_renderer->max_texture_size);
}

// unit: src/gl/gl.cpp
// replaces: void gl_device_t::swap_buffers()
void gl_device_t::swap_buffers()
{
    if (gl_sync.get_value()[0] != '0')
        gl.glFinish();
    if (port_on_swap) {
        gl.glFinish();  // observe the actual completed backbuffer
        if (glGetError() != GL_NO_ERROR) abort();
        port_on_swap();
    }
    if (!port_xbox_gl1_present(gl_sync.get_value()[0] != '0')) {
        error("<gl> actual native PBGL present failed");
        abort();
    }
    r_device_t::swap_buffers();
}
