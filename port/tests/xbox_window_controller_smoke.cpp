// No owner input or virtual pad. Real native SDK + actual PBGL window token,
// SDL2 genuine controller initialization and honest physical device census.
#include <windows.h>
#include <hal/video.h>
#include <stdint.h>
#include <string.h>
#include "port.h"
#include "xbox_system.h"
#include "xbox_pbgl_display.h"
#include "xbox_pbgl_compat.h"
#include "xbox_gamepad.h"

struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold;
    uint32_t window_token,width,height,frame,mode_count,focus_events,controller_init;
    uint32_t actual_count,connected_mask,rumble_mask,pad0_buttons,pad0_axis_bits[4],after_close,window_closed;
};
static_assert(sizeof(receipt_t)==108,"receipt width");
extern "C" {
alignas(16) volatile receipt_t duke_window_controller_receipt={
    {0x454b5544,0x444e4957,0x32444150,0x54504352},1,sizeof(receipt_t),0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,{},0,0
};
}
static bool ck(bool ok) { if(ok) duke_window_controller_receipt.checks++; return ok; }
static bool run() {
    if (!ck(port_xbox_system_start())) return false;
    if (!ck(port_window_open("missing display")==nullptr)) return false;
    void *cursor=nullptr;
    port_xbox_gl1_mode_t mode;
    bool supported=false;
    while (port_xbox_gl1_mode_next(&mode,&cursor)) {
        duke_window_controller_receipt.mode_count++;
        supported|=mode.width==640&&mode.height==480;
    }
    if (!ck(supported)) return false;
    if (!ck(port_xbox_gl1_open(640,480))) return false;
    port_xbox_gl1_reset_clients();
    HWND__ *token=port_window_open("Native window");
    duke_window_controller_receipt.window_token=(uint32_t)(uintptr_t)token;
    if (!ck(token&&token==port_window_open("Native window"))) return false;
    int w=0,h=0; port_window_size(&w,&h);
    duke_window_controller_receipt.width=w; duke_window_controller_receipt.height=h;
    if (!ck(w==640&&h==480)) return false;
    port_xbox_gl1_buffer_t f;
    if (!ck(port_xbox_gl1_backbuffer(&f)&&f.width==640&&f.height==480)) return false;
    duke_window_controller_receipt.frame=f.address;
    port_event_t event;
    if (port_next_event(&event)) {
        duke_window_controller_receipt.focus_events++;
        if (event.type!=PE_FOCUS) return false;
    }
    if (!ck(duke_window_controller_receipt.focus_events==1&&!port_next_event(&event))) return false;
    port_pads_open();
    duke_window_controller_receipt.controller_init=port_xbox_pads_started();
    if (!ck(port_xbox_pads_started())) return false;
    int n=port_pads_count();
    if (!ck(n>=0&&n<=PORT_PADS)) return false;
    duke_window_controller_receipt.actual_count=n;
    for (int i=0;i<n;i++) {
        if (!port_pad_name(i)[0]) return false;
        duke_window_controller_receipt.connected_mask|=1u<<i;
        if (port_pad_can_rumble(i)) duke_window_controller_receipt.rumble_mask|=1u<<i;
        port_pad_t p; port_pad_read(i,&p);
        if (i==0) {
            duke_window_controller_receipt.pad0_buttons=p.buttons;
            const float axes[]={p.x,p.y,p.rx,p.ry};
            for(unsigned j=0;j<4;j++) {
                uint32_t raw; memcpy(&raw,&axes[j],4);
                duke_window_controller_receipt.pad0_axis_bits[j]=raw;
            }
        }
        if (p.x < -1.f||p.x>1.f||p.y < -1.f||p.y>1.f||p.rx < -1.f||p.rx>1.f||p.ry < -1.f||p.ry>1.f) return false;
    }
    if (!ck(true)) return false;
    port_pads_close();
    duke_window_controller_receipt.after_close=port_pads_count();
    if (!ck(!port_xbox_pads_started()&&duke_window_controller_receipt.after_close==0)) return false;
    port_xbox_gl1_release_clients();
    port_xbox_gl1_close();
    port_window_close(); port_window_size(&w,&h);
    duke_window_controller_receipt.window_closed=!port_xbox_gl1_live()&&w==0&&h==0;
    if (!ck(duke_window_controller_receipt.window_closed&&!port_next_event(&event))) return false;
    return true;
}
int main() {
    bool pass=run();
    duke_window_controller_receipt.status=pass?1:2;
    duke_window_controller_receipt.hold=pass?0:duke_window_controller_receipt.checks+1;
    __sync_synchronize();
    duke_window_controller_receipt.sequence=1;
    for (;;) Sleep(1000);
}
