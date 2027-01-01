// Detached pure numeric parity for the exact zero-id source fast branch.
// Every modeled zero-id input has exactly the caller's zero backing/storage.
#include "xbox_source_texture_cache.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks;
static void ck(bool b){++checks;if(!b){fprintf(stderr,"HOLD %u\n",checks);abort();}}
static bool fast(port_xbox_cache_totals&t,const port_xbox_cache_item&i){
    if(!i.id)return port_xbox_cache_add_unloaded(t,i.flags);
    return port_xbox_cache_add(t,i);
}
static port_xbox_cache_item live(unsigned id){
    port_xbox_cache_item i;memset(&i,0,sizeof(i));i.id=id;i.flags=0x14du;i.physical=4096;i.source_bytes=4096;
    i.callbacks_ready=i.mem_live=true;i.refs=1;i.current=true;
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
    i.storage.kind=1;i.storage.owner_bytes=4096;i.storage.slot_bytes=4096;
    i.storage.live_slots=1;i.storage.release_bytes=4096;
#endif
    return i;
}
static void compare(port_xbox_cache_totals&a,port_xbox_cache_totals&b,const port_xbox_cache_item&i,bool want){
    unsigned char old[sizeof(i)];memcpy(old,&i,sizeof(i));
    ck(port_xbox_cache_add(a,i)==want);
    ck(fast(b,i)==want);
    ck(!memcmp(&a,&b,sizeof(a)));
    ck(!memcmp(&i,old,sizeof(i)));
}
int main(){
    const uint32_t high[]={0u,0x80000000u,0x40000000u,0xfffffc00u};
    for(unsigned seeded=0;seeded<2;++seeded)for(unsigned h=0;h<4;++h)for(unsigned f=0;f<1024;++f){
        port_xbox_cache_totals a,b;memset(&a,0,sizeof(a));memset(&b,0,sizeof(b));
        if(seeded)compare(a,b,live(1),true);
        port_xbox_cache_item i;memset(&i,0,sizeof(i));i.flags=high[h]|f;
        // These ordinary numeric metadata values are ignored for id0 by the
        // original branch. Their storage and physical remain exactly zero.
        i.source_bytes=f*37u;i.refs=f&3u;i.hw_refs=f>>2&3u;i.fixed=f>>4&3u;i.locked=f>>6&3u;
        i.callbacks_ready=(f&1)!=0;i.mem_live=(f&2)!=0;i.parent=(f&4)!=0;i.child=(f&8)!=0;
        i.transient=(f&16)!=0;i.current=(f&32)!=0;
        const bool want=(i.flags&0x40u)!=0&&!(i.flags&0x104u);
        compare(a,b,i,want);
        ck(a.items==seeded+(unsigned)want&&a.unloaded==(unsigned)want&&a.live==seeded);
    }
    // Actual sampled E03 matching-count shape, using only synthetic owners.
    port_xbox_cache_totals a,b;memset(&a,0,sizeof(a));memset(&b,0,sizeof(b));
    for(unsigned n=0;n<2099u;++n){
        if(n<240u)compare(a,b,live(n+1),true);
        else {port_xbox_cache_item i;memset(&i,0,sizeof(i));i.flags=0x40u;compare(a,b,i,true);}
    }
    ck(a.items==2099u&&a.live==240u&&a.unloaded==1859u&&a.physical==240u*4096u);
    printf("PASS unloaded cache %u checks, modes and complete totals identical\n",checks);return 0;
}
