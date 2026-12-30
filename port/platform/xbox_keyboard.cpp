// Genuine standard USB HID boot keyboard using the SDK USB class driver.
// Keep NXDK's existing XID/SDL2 gamepad path and USB core ownership intact.
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <usbh_lib.h>
#include <usbh_hid.h>
#include "port.h"
#include "xbox_keyboard.h"

namespace {
struct boot_report { uint8_t modifiers,reserved,keys[6]; };
static_assert(sizeof(boot_report)==8,"USB boot keyboard report");
struct keyboard_receipt {
    uint32_t magic[4],version,size,sequence,status,uid,vid,pid,
      attached,reports,down,up,dropped,malformed,last_pc,last_type;
    int32_t usb_error;
};
static_assert(sizeof(keyboard_receipt)==80,"keyboard receipt layout");
}
extern "C" {
alignas(16) volatile keyboard_receipt duke_usb_keyboard_receipt={
    {0x454b5544,0x44524f4b,0x31444948,0x54504352},1,sizeof(keyboard_receipt),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
namespace {
constexpr unsigned queue_size=32;
boot_report queue[queue_size],last;
volatile uint32_t wr,rd,received,drops,invalid;
volatile int usb_failure;
HID_DEV_T * volatile active;
uint32_t rejected_uid;
bool registered,enabled;
bool caps,num;
port_event_t pending[24];
unsigned pos,pending_count;
uint32_t seq,attached,downs,ups,last_pc,last_type,last_uid,last_vid,last_pid;
int last_error;

void publish(unsigned status) {
    __atomic_store_n(&duke_usb_keyboard_receipt.sequence,++seq,__ATOMIC_SEQ_CST);
    duke_usb_keyboard_receipt.status=status;
    duke_usb_keyboard_receipt.uid=last_uid;
    duke_usb_keyboard_receipt.vid=last_vid;
    duke_usb_keyboard_receipt.pid=last_pid;
    duke_usb_keyboard_receipt.attached=attached;
    duke_usb_keyboard_receipt.reports=__atomic_load_n(&received,__ATOMIC_ACQUIRE);
    duke_usb_keyboard_receipt.down=downs;duke_usb_keyboard_receipt.up=ups;
    duke_usb_keyboard_receipt.dropped=__atomic_load_n(&drops,__ATOMIC_ACQUIRE);
    duke_usb_keyboard_receipt.malformed=__atomic_load_n(&invalid,__ATOMIC_ACQUIRE);
    duke_usb_keyboard_receipt.last_pc=last_pc;duke_usb_keyboard_receipt.last_type=last_type;
    duke_usb_keyboard_receipt.usb_error=last_error;
    __atomic_store_n(&duke_usb_keyboard_receipt.sequence,++seq,__ATOMIC_RELEASE);
}
// Interrupt callback: copy only actual valid boot reports to a bounded SPSC
// queue. No engine call, logging, allocation, floating point or fake input.
void input_report(HID_DEV_T *device,uint16_t,int status,uint8_t *data,uint32_t length) {
    if (__atomic_load_n(&active,__ATOMIC_ACQUIRE)!=device) return;
    if (status) { __atomic_store_n(&usb_failure,status,__ATOMIC_RELEASE); return; }
    if (!data || length!=sizeof(boot_report) || data[1]!=0) {
        __atomic_add_fetch(&invalid,1,__ATOMIC_RELAXED);return;
    }
    for(unsigned i=2;i<8;++i) if(data[i]>=1&&data[i]<=3) {
        __atomic_add_fetch(&invalid,1,__ATOMIC_RELAXED);return;
    }
    uint32_t w=__atomic_load_n(&wr,__ATOMIC_RELAXED);
    uint32_t r=__atomic_load_n(&rd,__ATOMIC_ACQUIRE);
    if (w-r>=queue_size) { __atomic_add_fetch(&drops,1,__ATOMIC_RELEASE);return; }
    memcpy(&queue[w%queue_size],data,sizeof(boot_report));
    __atomic_add_fetch(&received,1,__ATOMIC_RELAXED);
    __atomic_store_n(&wr,w+1,__ATOMIC_RELEASE);
}
void disconnected(HID_DEV_T *device,int) {
    if (__atomic_load_n(&active,__ATOMIC_ACQUIRE)==device) {
        // The SDK owns disconnect and stops actual outstanding transfers.
        __atomic_store_n(&active,(HID_DEV_T *)nullptr,__ATOMIC_RELEASE);
        __atomic_store_n(&usb_failure,USBH_ERR_DISCONNECTED,__ATOMIC_RELEASE);
    }
    if (rejected_uid==device->uid) rejected_uid=0;
}
// Actual USB keyboard-page usage → the engine's existing PC set-1 code.
unsigned pc(uint8_t u) {
    static const uint8_t alpha[]={0x1e,0x30,0x2e,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,
        0x31,0x18,0x19,0x10,0x13,0x1f,0x14,0x16,0x2f,0x11,0x2d,0x15,0x2c};
    if(u>=4&&u<=29)return alpha[u-4];
    if(u>=30&&u<=39)return u-28;
    static const uint8_t common[]={0x1c,0x01,0x0e,0x0f,0x39,0x0c,0x0d,0x1a,0x1b,0x2b,0x2b,0x27,0x28,
        0x29,0x33,0x34,0x35,0x3a,0x3b,0x3c,0x3d,0x3e,0x3f,0x40,0x41,0x42,0x43,0x44,0x57,0x58,
        0xb7,0x46,0xc5,0xd2,0xc7,0xc9,0xd3,0xcf,0xd1,0xcd,0xcb,0xd0,0xc8,0x45,0xb5,0x37,0x4a,0x4e,
        0x9c,0x4f,0x50,0x51,0x4b,0x4c,0x4d,0x47,0x48,0x49,0x52,0x53,0x56,0xdd};
    if(u>=40&&u<40+sizeof(common))return common[u-40];
    static const uint8_t mods[]={0x1d,0x2a,0x38,0xdb,0x9d,0x36,0xb8,0xdc};
    if(u>=0xe0&&u<=0xe7)return mods[u-0xe0];
    return 0;
}
bool has(const boot_report &r,uint8_t u) {
    if(u>=0xe0&&u<=0xe7)return (r.modifiers&(1u<<(u-0xe0)))!=0;
    if(!u)return false;
    for(auto k:r.keys)if(k==u)return true;
    return false;
}
char text(uint8_t u,uint8_t mods) {
    if(mods&0x55)return 0; // real Ctrl/Alt/GUI keys don't enter text
    bool shift=(mods&0x22)!=0;
    if(u>=4&&u<=29)return (char)((shift!=caps?'A':'a')+u-4);
    if(u>=30&&u<=39)return (shift?"!@#$%^&*()":"1234567890")[u-30];
    if(u==40||u==88)return '\r';
    if(u==42)return '\b';
    if(u==43)return '\t';
    if(u>=44&&u<=56) {
        static const char normal[]={32,45,61,91,93,92,35,59,39,96,44,46,47};
        static const char shifted[]={32,95,43,123,125,124,126,58,34,126,60,62,63};
        return (shift?shifted:normal)[u-44];
    }
    if(u==84)return '/';if(u==85)return '*';if(u==86)return '-';if(u==87)return '+';
    if(num&&u>=89&&u<=97)return (char)('1'+u-89);
    if(num&&u==98)return '0';if(num&&u==99)return '.';
    return 0;
}
void emit(uint8_t usage,bool down,uint8_t mods) {
    unsigned code=pc(usage);
    if(!code||pending_count>=sizeof(pending)/sizeof(pending[0]))return;
    if(down&&usage==57)caps=!caps;
    if(down&&usage==83)num=!num;
    port_event_t &e=pending[pending_count++];
    memset(&e,0,sizeof(e));
    e.type=down?PE_KEY_DOWN:PE_KEY_UP;
    e.code=(int)code;e.shift=!!(mods&0x22);e.ctrl=!!(mods&0x11);e.alt=!!(mods&0x44);
    if(down)e.text[0]=text(usage,mods);
}
void transitions(const boot_report &next) {
    pos=pending_count=0;
    for(unsigned i=0;i<8;++i) {
        uint8_t u=(uint8_t)(0xe0+i);
        if(has(last,u)!=has(next,u))emit(u,has(next,u),next.modifiers);
    }
    for(unsigned i=0;i<6;++i) {
        uint8_t u=last.keys[i];
        bool duplicate=false;for(unsigned j=0;j<i;++j)duplicate|=last.keys[j]==u;
        if(u&&!duplicate&&!has(next,u))emit(u,false,next.modifiers);
    }
    for(unsigned i=0;i<6;++i) {
        uint8_t u=next.keys[i];
        bool duplicate=false;for(unsigned j=0;j<i;++j)duplicate|=next.keys[j]==u;
        if(u&&!duplicate&&!has(last,u))emit(u,true,next.modifiers);
    }
    last=next;
}
void flush_reports() {
    __atomic_store_n(&rd,__atomic_load_n(&wr,__ATOMIC_ACQUIRE),__ATOMIC_RELEASE);
    transitions(boot_report{});
}
void select_keyboard() {
    if(__atomic_load_n(&active,__ATOMIC_ACQUIRE))return;
    for(HID_DEV_T *d=usbh_hid_get_device_list();d;d=d->next) {
        if(d->bSubClassCode!=1||d->bProtocolCode!=1||d->uid==rejected_uid)continue;
        last_uid=d->uid;last_vid=d->idVendor;last_pid=d->idProduct;
        // Standard report protocol 0 is USB boot protocol; do not claim
        // an unsupported HID device or report until both actual calls pass.
        int status=usbh_hid_set_protocol(d,0);
        if(status==0) {
            __atomic_store_n(&active,d,__ATOMIC_RELEASE);
            status=usbh_hid_start_int_read(d,0,input_report);
        }
        if(status!=0) {
            __atomic_store_n(&active,(HID_DEV_T *)nullptr,__ATOMIC_RELEASE);
            rejected_uid=d->uid;last_error=status;publish(3);continue;
        }
        attached=1;last_error=0;publish(2);return;
    }
}
bool take_event(port_event_t *event) {
    if(pos>=pending_count)return false;
    *event=pending[pos++];
    if(event->type==PE_KEY_DOWN)++downs;else ++ups;
    last_pc=(uint32_t)event->code;last_type=(uint32_t)event->type;
    publish(attached?2:1);
    return true;
}
}
void port_xbox_keyboard_start() {
    if(!registered) {
        // SDK core init is genuinely idempotent. Register HID before SDL2
        // XID's first polling, so actual boot-attached keyboard is visible.
        usbh_core_init();
        usbh_hid_init();
        usbh_install_hid_conn_callback(nullptr,disconnected);
        registered=true;
    }
    enabled=true;publish(1);
}
void port_xbox_keyboard_stop() {
    if(!registered)return;
    enabled=false;
    HID_DEV_T *d=__atomic_exchange_n(&active,(HID_DEV_T *)nullptr,__ATOMIC_ACQ_REL);
    if(d)usbh_hid_stop_int_read(d,0);
    attached=0;flush_reports();publish(1);
}
bool port_xbox_keyboard_event(port_event_t *event) {
    if(!event||!registered)return false;
    if(take_event(event))return true;
    if(!enabled)return false;
    usbh_pooling_hubs();
    int failure=__atomic_exchange_n(&usb_failure,0,__ATOMIC_ACQ_REL);
    if(failure) {
        HID_DEV_T *d=__atomic_exchange_n(&active,(HID_DEV_T *)nullptr,__ATOMIC_ACQ_REL);
        if(d) { rejected_uid=d->uid;usbh_hid_stop_int_read(d,0); }
        attached=0;last_error=failure;flush_reports();publish(3);
        if(take_event(event))return true;
    }
    select_keyboard();
    while(true) {
        uint32_t r=__atomic_load_n(&rd,__ATOMIC_RELAXED),w=__atomic_load_n(&wr,__ATOMIC_ACQUIRE);
        if(r==w)return false;
        boot_report next=queue[r%queue_size];
        __atomic_store_n(&rd,r+1,__ATOMIC_RELEASE);
        transitions(next);
        if(take_event(event))return true;
    }
}
