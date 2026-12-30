// Real native HID keyboard/controller coexistence probe. All key events must
// come from an actual attached USB peripheral; no generated source input.
#include <windows.h>
#include <stdint.h>
#include "port.h"
#include "xbox_gamepad.h"
#include "xbox_keyboard.h"
struct receipt_t { uint32_t magic[4],version,size,sequence,status,pads_started,pads,events; };
extern "C" {
alignas(16) volatile receipt_t duke_usb_keyboard_smoke={
    {0x454b5544,0x44524f4b,0x324d4b53,0x54504352},1,sizeof(receipt_t),0,0,0,0,0
};
}
int main() {
    port_pads_open();
    duke_usb_keyboard_smoke.pads_started=port_xbox_pads_started();
    duke_usb_keyboard_smoke.pads=port_pads_count();
    duke_usb_keyboard_smoke.status=1;
    __atomic_store_n(&duke_usb_keyboard_smoke.sequence,2,__ATOMIC_RELEASE);
    for (;;) {
        port_event_t e;
        while(port_xbox_keyboard_event(&e))duke_usb_keyboard_smoke.events++;
        Sleep(5);
    }
}
