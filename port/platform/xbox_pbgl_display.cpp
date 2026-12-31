// Native PBGL fixed-function display owner, external MIT dependency pinned
// outside the source tree; no emulation of modern shader GL.
#include <hal/video.h>
#include <pbkit/pbkit.h>
#include <pbgl.h>
#include <GL/gl.h>
#include <stdint.h>
#include "xbox_pbgl_display.h"
#include "xbox_system.h"
#include "xbox_runtime_receipts.h"
#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

static bool live;
static int init_result;
static uint32_t receipt_seq,mode_attempts,mode_opens,present_attempts,presents;
static uint32_t draw_calls,indexed_draws,vertices,texture_uploads,subimages;
struct display_receipt_t {
    uint32_t magic[4],version,size,sequence,status,mode_attempts,mode_opens;
    int32_t init_result;
    uint32_t gl_error,width,height,pitch,submit_buffer,next_buffer;
    uint32_t present_attempts,presents,draw_calls,indexed_draws,vertices,
             texture_uploads,subimages,vbl_before,vbl_after,free_before_mode,
             free_after_mode,free_at_present,reserved;
};
static_assert(sizeof(display_receipt_t)==120,"display receipt layout");
extern "C" {
alignas(16) volatile display_receipt_t duke_xbox_display_receipt={
    {0x454b5544,0x50534944,0x314c4758,0x54504352},1,sizeof(display_receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
bool port_xbox_gl1_query_free_pages(uint32_t &out)
{
    MM_STATISTICS stats;
    memset(&stats,0,sizeof(stats));
    stats.Length=sizeof(stats);
    if (!NT_SUCCESS(MmQueryStatistics(&stats)) ||
        !stats.TotalPhysicalPages || stats.AvailablePages>stats.TotalPhysicalPages) return false;
    out=stats.AvailablePages;
    return true;
}
uint32_t port_xbox_gl1_free_pages()
{
    uint32_t pages=0;
    return port_xbox_gl1_query_free_pages(pages)?pages:0;
}
static uint32_t before_mode,after_mode,at_present;
#if defined(DUKEMP_XBOX_MEMORY_CENSUS)
#include "xbox_memory_census.inc"
#endif
static void publish(uint32_t status, GLenum error, const port_xbox_gl1_buffer_t *submitted,
                    const port_xbox_gl1_buffer_t *next,uint32_t before,uint32_t after)
{
    __atomic_store_n(&duke_xbox_display_receipt.sequence,++receipt_seq,__ATOMIC_SEQ_CST);
    duke_xbox_display_receipt.status=status;
    duke_xbox_display_receipt.mode_attempts=mode_attempts;
    duke_xbox_display_receipt.mode_opens=mode_opens;
    duke_xbox_display_receipt.init_result=init_result;
    duke_xbox_display_receipt.gl_error=error;
    const port_xbox_gl1_buffer_t *frame=submitted?submitted:next;
    duke_xbox_display_receipt.width=frame?frame->width:0;
    duke_xbox_display_receipt.height=frame?frame->height:0;
    duke_xbox_display_receipt.pitch=frame?frame->pitch:0;
    // This is the real last submitted GPU backbuffer, not a claim of current
    // front scanout: PBKit queues its flip until actual vblank.
    duke_xbox_display_receipt.submit_buffer=submitted?submitted->address:0;
    duke_xbox_display_receipt.next_buffer=next?next->address:0;
    duke_xbox_display_receipt.present_attempts=present_attempts;
    duke_xbox_display_receipt.presents=presents;
    duke_xbox_display_receipt.draw_calls=draw_calls;
    duke_xbox_display_receipt.indexed_draws=indexed_draws;
    duke_xbox_display_receipt.vertices=vertices;
    duke_xbox_display_receipt.texture_uploads=texture_uploads;
    duke_xbox_display_receipt.subimages=subimages;
    duke_xbox_display_receipt.vbl_before=before;
    duke_xbox_display_receipt.vbl_after=after;
    duke_xbox_display_receipt.free_before_mode=before_mode;
    duke_xbox_display_receipt.free_after_mode=after_mode;
    duke_xbox_display_receipt.free_at_present=at_present;
    __atomic_store_n(&duke_xbox_display_receipt.sequence,++receipt_seq,__ATOMIC_RELEASE);
}
void port_xbox_gl1_note_draw(unsigned count,bool indexed)
{
    ++draw_calls;
    if (indexed) ++indexed_draws;
    vertices+=count;
}
void port_xbox_gl1_note_texture(bool subimage)
{
    if (subimage) ++subimages; else ++texture_uploads;
}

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
    ++mode_attempts;
    before_mode=port_xbox_gl1_free_pages();
    after_mode=at_present=0;
    publish(1,GL_NO_ERROR,nullptr,nullptr,0,0);
    if (!XVideoSetMode(width, height, 32, REFRESH_DEFAULT)) {
        init_result=-101;
        publish(4,GL_NO_ERROR,nullptr,nullptr,0,0);
        return false;
    }
    // Explicit actual 32-bit linear color surface for known readback.
    pb_set_color_format(NV097_SET_SURFACE_FORMAT_COLOR_LE_A8R8G8B8, false);
#if defined(DUKEMP_XBOX_PBKIT_PUSH_KIB)
    static_assert(DUKEMP_XBOX_PBKIT_PUSH_KIB == 256, "only qualified push-buffer candidate");
    pb_size(DUKEMP_XBOX_PBKIT_PUSH_KIB * 1024u);
#endif
    init_result = pbgl_init(1);
    if (init_result) {
        after_mode=port_xbox_gl1_free_pages();
        publish(4,GL_NO_ERROR,nullptr,nullptr,0,0);
        return false;
    }
    live = true;
    port_xbox_gl1_buffer_t frame;
    GLenum error=glGetError();
    if (!port_xbox_gl1_backbuffer(&frame) || frame.width != (uint32_t)width ||
        frame.height != (uint32_t)height || error != GL_NO_ERROR) {
        pbgl_shutdown();
        live = false;
        init_result = -102;
        after_mode=port_xbox_gl1_free_pages();
        publish(4,error,nullptr,nullptr,0,0);
        return false;
    }
    ++mode_opens;
    after_mode=port_xbox_gl1_free_pages();
    publish(2,GL_NO_ERROR,nullptr,&frame,0,0);
#if defined(DUKEMP_XBOX_MEMORY_CENSUS)
    sample_memory_census(presents,true);
#endif
    return true;
}

bool port_xbox_gl1_present(bool sync)
{
    if (!live) return false;
    port_xbox_gl1_buffer_t submitted,next;
    if (!port_xbox_gl1_backbuffer(&submitted)) return false;
    DWORD before = pb_get_vbl_counter();
    ++present_attempts;
    // Status6 is an in-flight actual present, not a completed frame.
    // The current draw buffer is recorded as next, no submitted pointer.
    publish(6,GL_NO_ERROR,nullptr,&submitted,before,before);
    pbgl_set_swap_interval(sync ? 1 : 0);
    pbgl_swap_buffers();
    DWORD after = pb_get_vbl_counter();
    VIDEO_MODE mode = XVideoGetMode();
    // Frame clock smoothing only on an actually observed vblank wait.
    port_xbox_frame_sync((float)mode.refresh, sync && after != before && mode.refresh > 0);
    GLenum error=glGetError();
    bool next_ok=port_xbox_gl1_backbuffer(&next);
    at_present=port_xbox_gl1_free_pages();
    if (error!=GL_NO_ERROR || !next_ok) {
        publish(4,error,&submitted,next_ok?&next:nullptr,before,after);
        return false;
    }
    ++presents;
    publish(3,GL_NO_ERROR,&submitted,&next,before,after);
#if defined(DUKEMP_XBOX_MEMORY_CENSUS)
    sample_memory_census(presents,false);
#endif
    return true;
}

void port_xbox_gl1_close()
{
    if (!live) return;
    pbgl_shutdown();
    live = false;
    port_xbox_frame_sync(0.0f, false);
    at_present=port_xbox_gl1_free_pages();
    publish(5,GL_NO_ERROR,nullptr,nullptr,0,0);
#if defined(DUKEMP_XBOX_MEMORY_CENSUS)
    sample_memory_census(presents,true);
#endif
}
