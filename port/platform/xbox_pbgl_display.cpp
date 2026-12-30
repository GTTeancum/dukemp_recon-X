// Native PBGL fixed-function display owner, external MIT dependency pinned
// outside the source tree; no emulation of modern shader GL.
#include <hal/video.h>
#include <pbkit/pbkit.h>
#include <pbgl.h>
#include <GL/gl.h>
#include <stdint.h>
#include "xbox_pbgl_display.h"
#include "xbox_system.h"

static bool live;
static int init_result;

int port_xbox_gl1_init_result() { return init_result; }
bool port_xbox_gl1_live() { return live; }

bool port_xbox_gl1_mode_next(port_xbox_gl1_mode_t *out, void **cursor)
{
    if (!out || !cursor) return false;
    VIDEO_MODE mode;
    while (XVideoListModes(&mode, 32, REFRESH_DEFAULT, cursor)) {
        if (mode.width >= 512 && mode.height >= 384 && mode.bpp == 32 &&
            mode.refresh > 0) {
            *out = {mode.width, mode.height, mode.refresh};
            return true;
        }
    }
    return false;
}

bool port_xbox_gl1_backbuffer(port_xbox_gl1_buffer_t *out)
{
    if (!live || !out) return false;
    uint32_t width = pb_back_buffer_width(), height = pb_back_buffer_height();
    uint32_t pitch = pb_back_buffer_pitch();
    DWORD *address = pb_back_buffer();
    if (!width || !height || width > UINT32_MAX / 4 || pitch < width * 4 ||
        height > UINT32_MAX / pitch || !address) return false;
    out->address = (uint32_t)(uintptr_t)address;
    out->width = width;
    out->height = height;
    out->pitch = pitch;
    return true;
}

bool port_xbox_gl1_open(int width, int height)
{
    if (live || width <= 0 || height <= 0) { init_result = -100; return false; }
    if (!XVideoSetMode(width, height, 32, REFRESH_DEFAULT)) { init_result = -101; return false; }
    // Explicit actual 32-bit linear color surface for known readback.
    pb_set_color_format(NV097_SET_SURFACE_FORMAT_COLOR_LE_A8R8G8B8, false);
    init_result = pbgl_init(1);
    if (init_result) return false;
    live = true;
    port_xbox_gl1_buffer_t frame;
    if (!port_xbox_gl1_backbuffer(&frame) || frame.width != (uint32_t)width ||
        frame.height != (uint32_t)height || glGetError() != GL_NO_ERROR) {
        pbgl_shutdown();
        live = false;
        init_result = -102;
        return false;
    }
    return true;
}

bool port_xbox_gl1_present(bool sync)
{
    if (!live) return false;
    DWORD before = pb_get_vbl_counter();
    pbgl_set_swap_interval(sync ? 1 : 0);
    pbgl_swap_buffers();
    DWORD after = pb_get_vbl_counter();
    VIDEO_MODE mode = XVideoGetMode();
    // Frame clock smoothing only on an actually observed vblank wait.
    port_xbox_frame_sync((float)mode.refresh, sync && after != before && mode.refresh > 0);
    return glGetError() == GL_NO_ERROR;
}

void port_xbox_gl1_close()
{
    if (!live) return;
    pbgl_shutdown();
    live = false;
    port_xbox_frame_sync(0.0f, false);
}
