// Passive ownership accounting for the original whole-plane JPEG transform.
// No file, name, coefficient, pixel, texture or allocator state is changed.
#include <stdint.h>
#include <stddef.h>
#include "xbox_memory.h"
extern size_t port_block_size(void *);
struct jpeg_owner_receipt_t {
    uint32_t magic[4],version,size,sequence,status,reason,phase,samples,
        calls,scan_ok,transform_ok,convert_ok,success,failed,cleanups,empty_cleanups,alloc_failed,
        allocs[4],frees[4],live[4],requested[4],usable[4],
        current_requested,current_usable,peak_requested,peak_usable,
        duplicate_peak_requested,duplicate_peak_usable,maximum_requested,maximum_usable,
        memory_valid,total_pages,available_pages,minimum_free;
};
typedef char jpeg_owner_receipt_size[(sizeof(jpeg_owner_receipt_t)==208)?1:-1];
extern "C" { __attribute__((aligned(16))) volatile jpeg_owner_receipt_t duke_xbox_jpeg_owner_receipt={
    {0x454b5544,0x4745504a,0x314c4758,0x54504352},1,sizeof(jpeg_owner_receipt_t)
};}
struct jpeg_owner_slot_t {void *ptr;uint32_t requested,usable;};
static jpeg_owner_slot_t jpm_slots[4][4];
static jpeg_owner_receipt_t jpm;
static uint32_t jpm_seq,jpm_stage;
static bool jpm_active,jpm_pending,jpm_cleaned,jpm_have_min;
static const uint32_t jpm_limit=64u*1024u*1024u;
static void jpm_bad(unsigned why){if(!jpm.reason)jpm.reason=why;}
static void jpm_publish(unsigned phase){
    jpm.phase=phase;jpm.status=jpm.reason?2u:1u;++jpm.samples;
    port_xbox_memory_t m;
    if(port_xbox_memory_info(&m)&&m.page_bytes==4096u&&m.total_pages==16384u&&m.available_pages<=m.total_pages){
        if(!jpm_have_min||m.available_pages<jpm.minimum_free)jpm.minimum_free=m.available_pages;
        jpm_have_min=true;jpm.memory_valid=1;jpm.total_pages=m.total_pages;jpm.available_pages=m.available_pages;
    }else{jpm.memory_valid=0;jpm.total_pages=0;jpm.available_pages=0;}
    __atomic_store_n(&duke_xbox_jpeg_owner_receipt.sequence,++jpm_seq,__ATOMIC_SEQ_CST);
    const unsigned char *src=(const unsigned char*)&jpm+7u*sizeof(uint32_t);
    volatile unsigned char *dst=(volatile unsigned char*)&duke_xbox_jpeg_owner_receipt+7u*sizeof(uint32_t);
    for(unsigned n=0;n<sizeof(jpm)-7u*sizeof(uint32_t);++n)dst[n]=src[n];
    __atomic_store_n(&duke_xbox_jpeg_owner_receipt.sequence,++jpm_seq,__ATOMIC_RELEASE);
}
static void *jpm_ptr(unsigned i,unsigned kind){
    switch(kind){case 0:return comp[i].dc;case 1:return comp[i].ac;case 2:return comp[i].coef;default:return comp[i].pixels;}
}
static bool jpm_empty(){
    for(unsigned i=0;i<4;++i)for(unsigned k=0;k<4;++k)if(jpm_ptr(i,k)||jpm_slots[i][k].ptr)return false;
    return !jpm.current_requested&&!jpm.current_usable;
}
static void jpm_begin(){
    ++jpm.calls;
    if(jpm_active||jpm_pending||!jpm_empty())jpm_bad(1);
    jpm_active=true;jpm_cleaned=false;jpm_stage=0;jpm_publish(1);
}
static uint32_t jpm_plane(const jpeg_comp_t &c,int units){
    if(c.h<=0||c.h>15||c.v<=0||c.v>15||units<=0)return 0;
    const uint64_t bytes=(uint64_t)(unsigned)c.h*(unsigned)c.v*(unsigned)units*64u*sizeof(int);
    return bytes<=jpm_limit?(uint32_t)bytes:0u;
}
static void jpm_alloc(unsigned i,unsigned kind,uint32_t requested){
    if(jpm.reason)return;
    if(!jpm_active||jpm_pending||i>=4u||kind>=4u||!requested||requested>jpm_limit){jpm_bad(2);jpm_publish(2);return;}
    void *p=jpm_ptr(i,kind);
    if(!p){++jpm.alloc_failed;jpm_bad(3);jpm_publish(2);return;}
    if(jpm_slots[i][kind].ptr){jpm_bad(4);jpm_publish(2);return;}
    for(unsigned n=0;n<4;++n)for(unsigned k=0;k<4;++k)if(jpm_slots[n][k].ptr==p){jpm_bad(4);jpm_publish(2);return;}
    const size_t usable=port_block_size(p); // just-returned original owned base
    if(usable<requested||usable>jpm_limit||requested>jpm_limit-jpm.current_requested||usable>jpm_limit-jpm.current_usable){jpm_bad(5);jpm_publish(2);return;}
    if(kind==3u&&(!jpm_slots[i][2].ptr||jpm_slots[i][2].requested!=requested)){jpm_bad(6);jpm_publish(2);return;}
    jpeg_owner_slot_t &s=jpm_slots[i][kind];s.ptr=p;s.requested=requested;s.usable=(uint32_t)usable;
    ++jpm.allocs[kind];++jpm.live[kind];jpm.requested[kind]+=requested;jpm.usable[kind]+=(uint32_t)usable;
    jpm.current_requested+=requested;jpm.current_usable+=(uint32_t)usable;
    if(jpm.current_requested>jpm.peak_requested)jpm.peak_requested=jpm.current_requested;
    if(jpm.current_usable>jpm.peak_usable)jpm.peak_usable=jpm.current_usable;
    if(jpm.requested[3]>jpm.duplicate_peak_requested)jpm.duplicate_peak_requested=jpm.requested[3];
    if(jpm.usable[3]>jpm.duplicate_peak_usable)jpm.duplicate_peak_usable=jpm.usable[3];
    if(requested>jpm.maximum_requested)jpm.maximum_requested=requested;
    if(usable>jpm.maximum_usable)jpm.maximum_usable=(uint32_t)usable;
    jpm_publish(2);
}
static void jpm_phase(unsigned stage){
    if(!jpm_active||jpm_pending||stage<1u||stage>3u||stage!=jpm_stage+1u)jpm_bad(7);
    if(!jpm.reason){
        const unsigned n=(unsigned)scan.components;
        if(!n||n>4u||jpm.live[0]!=n||jpm.live[1]!=n||jpm.live[2]!=n||
           jpm.live[3]!=(stage==1u?0u:n)||(stage>=2u&&jpm.requested[3]!=jpm.requested[2]))jpm_bad(7);
    }
    jpm_stage=stage;
    if(stage==1u)++jpm.scan_ok;
    else if(stage==2u)++jpm.transform_ok;
    else if(stage==3u)++jpm.convert_ok;
    jpm_publish(2u+stage);
}
static void jpm_before_cleanup(){
    if(jpm_pending)jpm_bad(8);
    jpm_pending=true;
    if(!jpm.reason)for(unsigned i=0;i<4;++i)for(unsigned k=0;k<4;++k)
        if(jpm_ptr(i,k)!=jpm_slots[i][k].ptr)jpm_bad(9);
}
static void jpm_after_cleanup(){
    if(!jpm_pending)jpm_bad(8);
    jpm_pending=false;
    // This runs only AFTER the original free loop and comp zeroing returned.
    for(unsigned i=0;i<4;++i)for(unsigned k=0;k<4;++k)if(jpm_ptr(i,k))jpm_bad(10);
    if(!jpm.reason){
        for(unsigned k=0;k<4;++k){
            jpm.frees[k]+=jpm.live[k];jpm.live[k]=jpm.requested[k]=jpm.usable[k]=0;
        }
        memset(jpm_slots,0,sizeof(jpm_slots));jpm.current_requested=jpm.current_usable=0;
    }
    ++jpm.cleanups;if(!jpm_active)++jpm.empty_cleanups;else jpm_cleaned=true;
    jpm_publish(6);
}
static void jpm_finish(bool success){
    if(!jpm_active||jpm_pending||!jpm_cleaned||!jpm_empty()||(success&&jpm_stage!=3u))jpm_bad(11);
    if(!jpm.reason)for(unsigned k=0;k<4;++k)if(jpm.allocs[k]!=jpm.frees[k])jpm_bad(11);
    jpm_active=false;
    if(success)++jpm.success;else ++jpm.failed;
    jpm_publish(success?7u:8u);
}
