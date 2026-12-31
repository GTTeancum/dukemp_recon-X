// Detached native same-keyboard stable scheduling test. Genuine HID only;
// original endpoint descriptor stays unchanged, and actual active UTR/ED
// cadence must remain the original intended first-start cadence.
#include <windows.h>
#include <stdint.h>
#include <usbh_lib.h>
#include <usbh_hid.h>
#include <ohci.h>
#include "port.h"
#include "xbox_gamepad.h"
#include "xbox_keyboard.h"

extern "C" {
volatile uint32_t duke_hid_test_starts,duke_hid_test_stops;
volatile int32_t duke_hid_test_start_ret,duke_hid_test_stop_ret;
}
struct Row {
    uint32_t uid,vid,pid,endpoint,before_interval,attached_interval,after_interval;
    uint32_t before_slots,attached_slots,after_slots,start_calls,stop_calls;
    int32_t start_ret,stop_ret;
    uint32_t expected_pc,downs,ups,other,closed,pads_after;
    uint32_t before_pipe,attached_pipe,report_pipe,after_pipe;
    uint32_t transfer_interval,ed_interval,report_interval,report_slots,
             report_transfer_interval,report_ed_interval;
};
struct Receipt {
    uint32_t magic[4],version,size,sequence,status,hold,cycle,phase,checks;
    Row rows[4];
};
static_assert(sizeof(Row)==120,"row ABI");
static_assert(sizeof(Receipt)==528,"receipt ABI");
extern "C" {alignas(16) volatile Receipt duke_hid_restart_receipt={
    {0x454b5544,0x52444948,0x3246494c,0x54504352},2,sizeof(Receipt),0,0,0,0,0,0,{}
};}
static uint32_t seq,checks;
static void publish(unsigned i,unsigned phase,unsigned status,unsigned hold,const Row &r) {
    auto &p=duke_hid_restart_receipt;
    __atomic_store_n(&p.sequence,++seq,__ATOMIC_SEQ_CST);
    p.cycle=i+1;p.phase=phase;p.status=status;p.hold=hold;p.checks=checks;
    const unsigned char *in=reinterpret_cast<const unsigned char *>(&r);
    volatile unsigned char *out=reinterpret_cast<volatile unsigned char *>(&p.rows[i]);
    for(unsigned k=0;k<sizeof(Row);++k)out[k]=in[k];
    __atomic_store_n(&p.sequence,++seq,__ATOMIC_RELEASE);
}
[[noreturn]] static void hold(unsigned i,unsigned why,const Row &r) {
    publish(i,5,2,why,r);for(;;)Sleep(100);
}
static HID_DEV_T *one_keyboard(uint32_t required_uid) {
    HID_DEV_T *result=nullptr;
    for(HID_DEV_T *d=usbh_hid_get_device_list();d;d=d->next) {
        if(d->bSubClassCode!=1||d->bProtocolCode!=1)continue;
        if(result||(required_uid&&d->uid!=required_uid))return nullptr;
        result=d;
    }
    return result;
}
// Read only the active known SDK keyboard interface and its genuine
// interrupt-in endpoint's ordinary owner and transfer-slot metadata.
static bool observe(uint32_t uid,Row &r,uint32_t &interval,uint32_t &slots,uint32_t &pipe,
                    uint32_t *transfer_interval=nullptr,uint32_t *ed_interval=nullptr) {
    HID_DEV_T *d=one_keyboard(uid);
    if(!d||!d->iface)return false;
    EP_INFO_T *ep=usbh_iface_find_ep((IFACE_T *)d->iface,0,EP_ADDR_DIR_IN|EP_ATTR_TT_INT);
    if(!ep||!(ep->bEndpointAddress&EP_ADDR_DIR_IN))return false;
    if(r.uid&&(r.uid!=d->uid||r.vid!=d->idVendor||r.pid!=d->idProduct||
               r.endpoint!=ep->bEndpointAddress))return false;
    r.uid=d->uid;r.vid=d->idVendor;r.pid=d->idProduct;r.endpoint=ep->bEndpointAddress;
    interval=ep->bInterval;slots=0;pipe=ep->hw_pipe!=nullptr;
    const UTR_T *transfer=nullptr;
    for(unsigned j=0;j<CONFIG_HID_DEV_MAX_PIPE;++j) {
        if(d->utr_list[j]&&d->utr_list[j]->ep==ep) {
            ++slots;transfer=d->utr_list[j];
        }
    }
    if(transfer_interval||ed_interval) {
        // Only while the same known attached endpoint has its actual sole
        // live transfer owner. Read public SDK scheduling metadata, not
        // payload, an address supplied externally, or hardware registers.
        if(!transfer_interval||!ed_interval||slots!=1||!transfer||!pipe||
           transfer->interval<0||transfer->interval>255)return false;
        *transfer_interval=(uint32_t)transfer->interval;
        const volatile ED_T *ed=static_cast<const volatile ED_T *>(ep->hw_pipe);
        *ed_interval=ed->bInterval;
    }
    return true;
}
static bool event(Row &r) {
    port_event_t e;
    if(!port_xbox_keyboard_event(&e))return false;
    if((uint32_t)e.code!=r.expected_pc){++r.other;return true;}
    if(e.type==PE_KEY_DOWN)++r.downs;
    else if(e.type==PE_KEY_UP)++r.ups;
    else ++r.other;
    return true;
}
int main() {
    const uint32_t keys[4]={0x1e,0x30,0x2e,0x20}; // actual a,b,c,d
    uint32_t uid=0,first_interval=0;
    for(unsigned i=0;i<4;++i) {
        Row r={};r.expected_pc=keys[i];
        uint32_t start0=__atomic_load_n(&duke_hid_test_starts,__ATOMIC_ACQUIRE);
        uint32_t stop0=__atomic_load_n(&duke_hid_test_stops,__ATOMIC_ACQUIRE);
        port_pads_open();
        if(!port_xbox_pads_started())hold(i,1,r);
        ++checks;publish(i,1,0,0,r);
        uint32_t t=GetTickCount();
        do {
            usbh_pooling_hubs();
            if(observe(uid,r,r.before_interval,r.before_slots,r.before_pipe))break;
            if(GetTickCount()-t>=45000u)hold(i,2,r);
            Sleep(5);
        }while(true);
        if(!r.uid||r.before_slots||r.before_pipe||r.before_interval==0u||r.before_interval>127u)hold(i,3,r);
        if(!uid)uid=r.uid;
        if(!i)first_interval=r.before_interval;
        if(r.before_interval!=first_interval)hold(i,12,r);
        ++checks;
        // The existing source selects the keyboard on its first normal poll.
        // Require no stale actual key before the operator sees phase2.
        if(event(r))hold(i,4,r);
        if(!observe(uid,r,r.attached_interval,r.attached_slots,r.attached_pipe,
                    &r.transfer_interval,&r.ed_interval))hold(i,5,r);
        r.start_calls=__atomic_load_n(&duke_hid_test_starts,__ATOMIC_ACQUIRE)-start0;
        r.start_ret=__atomic_load_n(&duke_hid_test_start_ret,__ATOMIC_ACQUIRE);
        if(r.start_calls!=1||r.start_ret!=0||r.attached_slots!=1||!r.attached_interval)hold(i,6,r);
        if(r.attached_interval!=first_interval||r.transfer_interval!=2u*first_interval||
           r.ed_interval!=r.transfer_interval||!r.attached_pipe)hold(i,12,r);
        ++checks;publish(i,2,0,0,r); // root may now send actual one key down/up
        t=GetTickCount();
        for(;;) {
            if(event(r))publish(i,2,0,0,r);
            if(r.other||r.downs>1||r.ups>1||r.ups>r.downs)hold(i,7,r);
            if(r.downs==1&&r.ups==1)break;
            if(GetTickCount()-t>=45000u)hold(i,8,r);
            Sleep(5);
        }
        ++checks;publish(i,3,0,0,r);
        if(!observe(uid,r,r.report_interval,r.report_slots,r.report_pipe,
                    &r.report_transfer_interval,&r.report_ed_interval)||
           r.report_interval!=first_interval||r.report_slots!=1||!r.report_pipe||
           r.report_transfer_interval!=r.transfer_interval||r.report_ed_interval!=r.ed_interval)hold(i,13,r);
        ++checks;publish(i,3,0,0,r);
        port_pads_close();
        r.stop_calls=__atomic_load_n(&duke_hid_test_stops,__ATOMIC_ACQUIRE)-stop0;
        r.stop_ret=__atomic_load_n(&duke_hid_test_stop_ret,__ATOMIC_ACQUIRE);
        r.pads_after=port_pads_count();
        if(!observe(uid,r,r.after_interval,r.after_slots,r.after_pipe))hold(i,9,r);
        r.closed=!port_xbox_pads_started()&&!r.pads_after&&!r.after_slots&&!r.after_pipe&&r.stop_calls==1&&r.stop_ret==0;
        if(!r.closed)hold(i,10,r);
        for(unsigned j=0;j<8;++j)if(event(r))hold(i,11,r);
        ++checks;
        // Original descriptor restored is not enough: it must have stayed
        // unchanged during both start and actual report resubmission.
        if(r.after_interval!=first_interval)hold(i,14,r);
        publish(i,4,i==3?1u:0u,0,r);
    }
    for(;;)Sleep(100);
}
