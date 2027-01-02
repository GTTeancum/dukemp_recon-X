#include "xbox_id_capacity_measure.inc"
#include <stdio.h>
#include <stdlib.h>
static unsigned long tid=28;
extern "C" unsigned long GetCurrentThreadId(void){return tid;}
static unsigned checks;
static void ck(bool ok){if(!ok){printf("HOLD %u\n",checks+1);exit(1);}++checks;}
static void note(unsigned k,int o,size_t a,int n,size_t b){
    idcap_note(k,o,o!=0,a,n,n!=0,b,20);
    ck(duke_xbox_id_capacity_receipt.status==1&&!duke_xbox_id_capacity_receipt.invalid);
    ck(idcap_valid(duke_xbox_id_capacity_receipt));
}
static void reset(){
    volatile idcap_receipt_t &r=duke_xbox_id_capacity_receipt;
    volatile unsigned char *p=(volatile unsigned char*)&r;
    for(unsigned i=6u*sizeof(uint32_t);i<sizeof(r);++i)p[i]=0;
    idcap_busy=0;tid=28;
}
int main(){
    volatile idcap_receipt_t &r=duke_xbox_id_capacity_receipt;
    note(1,0,0,0,0);note(1,0,0,0,0);note(1,0,0,0,0);
    ck(r.live_objects==3&&r.live_arrays==0);
    note(2,0,0,256,5132);note(2,0,0,1024,20492);
    ck(r.live_req==25600&&r.live_usable==25624&&r.bin[0].arrays==1&&r.bin[1].arrays==1);
    note(2,256,5132,2048,40972);note(2,1024,20492,4096,81932);
    ck(r.live_objects==3&&r.live_arrays==2&&r.live_req==122880&&r.live_usable==122904);
    ck(r.bin[0].arrays==0&&r.bin[1].arrays==1&&r.bin[2].arrays==1);
    ck(r.peak_req==122880&&r.peak_usable==122904&&r.max_req==81920&&r.max_usable==81932);
    ck(r.grow_first==2&&r.grow_resize==2&&r.events==7&&r.sequence==14);
    note(3,2048,40972,0,0);note(3,0,0,0,0);note(3,4096,81932,0,0);
    ck(r.live_objects==0&&r.live_arrays==0&&r.live_req==0&&r.live_usable==0);
    ck(r.ctors==3&&r.dtors==3&&r.drop_array==2&&r.events==10&&r.sequence==20);
    ck(idcap_u64(r.added_req_lo,r.added_req_hi)==148480&&idcap_u64(r.retired_req_lo,r.retired_req_hi)==148480);
    ck(idcap_u64(r.added_use_lo,r.added_use_hi)==148528&&idcap_u64(r.retired_use_lo,r.retired_use_hi)==148528);
    for(unsigned i=0;i<6;++i)ck(!r.bin[i].arrays&&!r.bin[i].requested&&!r.bin[i].usable);
    reset();note(1,0,0,0,0);tid=29;idcap_note(1,0,false,0,0,false,0,20);ck(r.invalid==2&&r.events==1);
    reset();note(1,0,0,0,0);idcap_note(2,0,false,0,257,true,5140,20);ck(r.invalid==8&&r.events==1);
    reset();note(1,0,0,0,0);idcap_note(2,0,false,0,256,true,5119,20);ck(r.invalid==8&&r.events==1);
    reset();note(1,0,0,0,0);note(2,0,0,256,5132);idcap_note(3,0,false,0,0,false,0,20);ck(r.invalid==16&&r.events==2);
    printf("PASS %u numeric id owner checks\n",checks);
}
