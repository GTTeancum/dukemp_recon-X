// Xbox has one actual fullscreen display. HWND__ is the engine's existing
// opaque handle to it; only a live PBGL allocation may create this token.
#include "xbox_pbgl_display.h"
#include "xbox_pbgl_compat.h"
#include "port.h"
#include <hal/video.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct HWND__ {
    uint32_t width, height;
    bool bound, focused;
};
static HWND__ window;
static bool focus_pending;
static int view_width, view_height;
void (*port_on_hide)();
void (*port_on_swap)();
void (*port_on_bucket)(const r_bucket_t *);
bool (*port_mind)(class entity_t *, unsigned int *);
void (*port_reach)(const vec3_t &, float *, float *);
float port_widescreen, port_widescreen_try=-1.0f;
port_control_t port_controls[PORT_CONTROLS];
bool port_controls_shown, port_controls_in_shot;
port_situation_t port_situation;

// No touch display is physically present on this controller-only console.
// The original shared control state is initialized normally by its owner.
bool port_has_touch() { return false; }
bool port_touch_first() { return false; }
void port_finger_area(int *x,int *y,int *width,int *height) {
    *x=0; *y=0;
    port_window_size(width,height);
}

HWND__ *port_window_open(const char *)
{
    port_xbox_gl1_buffer_t frame;
    if (!port_xbox_gl1_backbuffer(&frame)) return nullptr;
    if (!window.bound) {
        window={frame.width,frame.height,true,true};
        focus_pending=true;
    } else if (window.width!=frame.width || window.height!=frame.height)
        return nullptr;
    view_width=(int)frame.width; view_height=(int)frame.height;
    return &window;
}

void port_window_close()
{
    // Graphics mode_shutdown releases all source textures and closes the
    // real context before hw_set_new_context destroys the window token.
    // The engine owns resource ordering; this is only window lifetime.
    window={}; focus_pending=false; view_width=view_height=0;
}

void port_window_size(int *w,int *h)
{
    port_xbox_gl1_buffer_t frame;
    if (window.bound && port_xbox_gl1_backbuffer(&frame)) {
        *w=(int)frame.width; *h=(int)frame.height;
    } else { *w=0; *h=0; }
}

void port_screen_size(int *w,int *h)
{
    const VIDEO_MODE mode=XVideoGetMode();
    *w=mode.width; *h=mode.height;
}

void port_window_mode(int width,int height,bool fullscreen)
{
    // Source mode selection and PBGL own real mode transitions. Do not
    // reprogram the hardware behind the live renderer or claim a desktop.
    if (window.bound && (!fullscreen || width!=(int)window.width || height!=(int)window.height)) {
        static int last_w,last_h;
        static bool last_full;
        if (width!=last_w || height!=last_h || fullscreen!=last_full) {
            printf("DukeMP Xbox mode retains actual %ux%u fullscreen; requested %dx%d (%d)\n",
                   window.width,window.height,width,height,(int)fullscreen);
            last_w=width; last_h=height; last_full=fullscreen;
        }
    }
}
void port_window_resize(int w,int h) { port_window_mode(w,h,true); }

void port_view_size(int w,int h)
{
    int actual_w,actual_h; port_window_size(&actual_w,&actual_h);
    if (actual_w>0 && actual_h>0 && w==actual_w && h==actual_h) {
        view_width=w; view_height=h;
    }
}

bool port_next_event(port_event_t *e)
{
    if (!e || !window.bound || !port_xbox_gl1_live() || !focus_pending)
        return false;
    // The real fullscreen window became active; no simulated pad input,
    // desktop keyboard, pointer, user choice or synthetic close event.
    memset(e,0,sizeof(*e));
    e->type=PE_FOCUS;
    focus_pending=false;
    return true;
}
void port_pointer_grab(bool) {
    // No OS mouse capture on the controller-only native platform.
}

void port_edges(float *x,float *y)
{
    if (view_width<=0 || view_height<=0) { *x=*y=1.0f; return; }
    float wide=(float)(view_width*3)/(float)(view_height*4);
    *x=wide>1.0f?wide:1.0f; *y=wide<1.0f?1.0f/wide:1.0f;
}
float port_menu_angle(float fov)
{
    float x,y; port_edges(&x,&y);
    if (view_width>0 && (float)view_height/view_width>x)
        x=(float)view_height/view_width;
    return x==1.0f?fov:atanf(tanf(fov*(3.14159265358979323846f/360.f))*x)*(360.f/3.14159265358979323846f);
}
float port_camera_angle(float fov)
{
    float x,y; port_edges(&x,&y);
    float wide=port_widescreen_try>=0.f?port_widescreen_try:port_widescreen;
    if (wide<0.f) wide=0.f; if (wide>1.f) wide=1.f;
    x=1.f+wide*(x-1.f);
    return x==1.f?fov:atanf(tanf(fov*(3.14159265358979323846f/360.f))*x)*(360.f/3.14159265358979323846f);
}
// The currently shared port UI overlay has relabeled these entries.
// Until its Xbox-original variant is selected, do not mismatch its labels.
const char *port_menu_label(const char *key,const char *text) {
    static const char *const labels[][2]={
        {"i_resolution","RENDER SCALE"}, {"i_gfx_driver","WIDESCREEN VIEW"},
        {"i_gfx_renderer","VSYNC"}, {"i_tex_quality","FRAME LIMIT"}
    };
    if (key) for (const auto &label:labels)
        if (!strcmp(key,label[0])) return label[1];
    return text;
}
int port_next_scale(int) { return 100; }
int port_next_rate(int rate) {
    static const int rates[]={30,60};
    for (int r:rates) if (r>rate) return r;
    return 0;
}
