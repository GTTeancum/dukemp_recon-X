// Pure positive numeric parity; no game assets, texture operations or source lookup.
#include "xbox_source_texture_cache.h"
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
extern "C" bool duke_xbox_source_cache_add_optimized(port_xbox_cache_totals &,const port_xbox_cache_item &);
static unsigned checks,cases,items;
static void ck(bool b){++checks;if(!b){fprintf(stderr,"HOLD check=%u cases=%u items=%u\n",checks,cases,items);abort();}}
static port_xbox_cache_totals reference_totals,fast_totals,expected;
static void begin(){
 memset(&reference_totals,0,sizeof(reference_totals));memset(&fast_totals,0,sizeof(fast_totals));memset(&expected,0,sizeof(expected));++cases;
}
static void oracle_add(const port_xbox_cache_item &z) {
 ++expected.items;
 if(!z.id){++expected.unloaded;return;}
 ++expected.live;expected.seen[z.id/32]|=(uint32_t)1<<(z.id%32);
 if((z.flags&4u)==0)++expected.dirty;
 if(z.refs!=0||z.hw_refs!=0)++expected.referenced;
 if(z.fixed!=0||z.locked!=0)++expected.locked_or_fixed;
 if(z.parent||z.child||z.transient||((z.flags&0x82u)!=0))++expected.dependent;
 if((z.flags&8u)==0||!z.mem_live||z.source_bytes==0)++expected.missing_cpu;
 if(z.flags!=0x14d)++expected.noneligible_flags;
 bool retain=z.flags==0x14d&&z.callbacks_ready&&z.mem_live&&z.source_bytes&&
   !(z.hw_refs||z.fixed||z.locked||z.parent||z.child||z.transient);
 bool elig=retain&&!z.refs,ref=retain&&z.refs,cold=ref&&!z.current;
 uint32_t q[4]={z.physical,elig?z.physical:0u,ref?z.physical:0u,cold?z.physical:0u};
 if(z.storage.kind==2u){
  unsigned slot=z.storage.owner_token-1,cl=1;while((256u<<(cl-1))!=z.storage.slot_bytes)++cl;
  uint64_t bit=(uint64_t)1<<slot;
  if(!(expected.storage_account.seen[0]&bit)){
   expected.storage_account.slot_class[slot]=(uint8_t)cl;
   expected.storage_account.live_slots[slot]=(uint8_t)z.storage.live_slots;
   ++expected.storage_account.pages;
  }
  ++expected.storage_account.observed_slots[slot];++expected.storage_account.slots;
  for(unsigned k=0;k<4;++k)if(q[k]){
    if(expected.storage_account.seen[k]&bit)q[k]=0;
    else expected.storage_account.seen[k]|=bit;
  }
 }
 expected.physical+=q[0];
 if(elig){++expected.eligible;expected.eligible_physical+=q[1];expected.eligible_cpu+=z.source_bytes;if(expected.max_eligible_physical<z.physical)expected.max_eligible_physical=z.physical;}
 if(ref){++expected.referenced_retained;expected.referenced_physical+=q[2];expected.referenced_cpu+=z.source_bytes;}
 if(cold){++expected.cold;expected.cold_physical+=q[3];expected.cold_cpu+=z.source_bytes;
   if(z.storage.release_bytes){++expected.cold_releasable;expected.cold_releasable_physical+=z.storage.release_bytes;}}
}
static void add(const port_xbox_cache_item &z) {
 unsigned char copy[sizeof(z)];memcpy(copy,&z,sizeof(z));
 ck(port_xbox_cache_add(reference_totals,z));ck(duke_xbox_source_cache_add_optimized(fast_totals,z));
 oracle_add(z);++items;
 ck(!memcmp(&reference_totals,&fast_totals,sizeof(reference_totals)));
 ck(!memcmp(&reference_totals,&expected,sizeof(reference_totals)));
 ck(!memcmp(copy,&z,sizeof(z)));
}
static port_xbox_cache_item make(unsigned id,unsigned m) {
 port_xbox_cache_item z={};z.id=id;z.flags=0x14du;
 if(m&1u)z.flags&=~4u;
 if(m&2u)z.flags&=~8u;
 z.source_bytes=(m&4u)?0:512+id;z.refs=(m&8u)?1:0;
 z.hw_refs=(m&16u)?1:0;z.fixed=(m&32u)?1:0;z.locked=(m&64u)?1:0;
 z.callbacks_ready=!(m&128u);z.mem_live=!(m&256u);
 z.parent=(m&512u)!=0;z.child=(m&1024u)!=0;z.transient=(m&2048u)!=0;z.current=(m&4096u)!=0;
 return z;
}
int main(){
 for(unsigned m=0;m<8192u;++m){
  begin();port_xbox_cache_item z=make(1,m);z.physical=4096;z.storage.kind=1;z.storage.owner_bytes=4096;z.storage.slot_bytes=2048;z.storage.live_slots=1;z.storage.release_bytes=4096;add(z);
 }
 for(unsigned k=0;k<128u;++k){
  begin();unsigned next=1;
  for(unsigned n=0;n<128u;++n){port_xbox_cache_item z={};z.flags=0x40;add(z);}
  for(unsigned n=0;n<128u;++n){
   port_xbox_cache_item z=make(next++,((k*53+n*19)&8191u));
   if(n%3==0){z.flags=0x14d;z.source_bytes=1024;z.callbacks_ready=z.mem_live=true;z.parent=z.child=z.transient=false;z.hw_refs=z.fixed=z.locked=0;z.refs=(n/3)%2;z.current=(n/3)%3==0;}
   z.physical=((n%8)+1)*4096;z.storage.kind=1;z.storage.owner_bytes=z.physical;z.storage.slot_bytes=z.physical;z.storage.live_slots=1;z.storage.release_bytes=z.physical;add(z);
  }
  for(unsigned p=1;p<=64;++p){unsigned slot=256u<<((p+k)%4),cap=4096u/slot,n=1+(p*13+k*7)%cap;
   for(unsigned j=0;j<n;++j){
    port_xbox_cache_item z=make(next++,((p*67+j*37+k*97)&8191u));
    if(j%3!=2){z.flags=0x14d;z.source_bytes=1024;z.callbacks_ready=z.mem_live=true;z.parent=z.child=z.transient=false;z.hw_refs=z.fixed=z.locked=0;z.refs=(j+k)%2;z.current=(j+k)%3==0;}
    z.physical=4096;z.storage.kind=2;z.storage.owner_token=p;z.storage.owner_bytes=4096;z.storage.slot_bytes=slot;z.storage.live_slots=n;z.storage.release_bytes=n==1?4096u:0u;add(z);
   }
  }
  ck(expected.storage_account.pages==64&&next<4096&&expected.unloaded==128);
 }
 printf("PASS %u checks %u cases %u items\n",checks,cases,items);return 0;
}
