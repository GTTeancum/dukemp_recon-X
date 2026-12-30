#include "xbox_vfs_bucket_measure.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
struct state_t{uint32_t entries,capacity;bool live;};
static uint32_t rnd=0x5b123711;
static uint32_t next(){rnd=rnd*1664525u+1013904223u;return rnd^(rnd>>13);}
static int32_t total[5]={};static uint32_t calls,denials;
static port_xbox_vfs_bucket_sample sample(const state_t&s){
    if(!s.live)return {0,0};
    uint32_t requested=s.capacity*4u;
    return {s.entries+1u,((requested+4u+15u)/16u)*16u-4u}; // synthetic aligned chunk model
}
static void verify(const state_t *states,unsigned count){
    int32_t ref[5]={};
    for(unsigned i=0;i<count;++i){const state_t&s=states[i];if(!s.live)continue;
        uint32_t used=s.entries+1u,requested=s.capacity*4u;
        ++ref[0];ref[1]+=used;ref[2]+=((requested+19u)/16u)*16u-4u;
        ref[3]+=(int32_t)(((used+7u)/8u)*8u*4u);ref[4]+=(int32_t)(((used+15u)/16u)*16u*4u);
    }
    for(unsigned i=0;i<5;++i)assert(total[i]==ref[i]&&total[i]>=0);
}
static void apply(state_t *states,unsigned count,unsigned i,port_xbox_vfs_bucket_event event,uint32_t removed){
    state_t &s=states[i];port_xbox_vfs_bucket_sample old=sample(s);
    switch(event){
      case PB_ADD:
        if(!s.live){s.live=true;s.entries=1;s.capacity=16;}
        else {uint32_t old_slots=s.entries+1u;if(!(old_slots%16u))s.capacity=old_slots+16u;++s.entries;}
        break;
      case PB_PRUNE:assert(s.live&&removed<=s.entries);s.entries-=removed;break;
      case PB_REMOVE_ONE:assert(s.live&&s.entries);--s.entries;break;
      case PB_RELEASE_EMPTY:assert(s.live&&!s.entries);s={0,0,false};break;
    }
    port_xbox_vfs_bucket_sample now=sample(s);port_xbox_vfs_bucket_delta d={};
    assert(port_xbox_vfs_bucket_change(event,old,now,d));++calls;
    total[0]+=d.owners;total[1]+=d.slots;total[2]+=d.usable;total[3]+=d.ideal8;total[4]+=d.ideal16;
    verify(states,count);
}
static void bad(port_xbox_vfs_bucket_event e,port_xbox_vfs_bucket_sample a,port_xbox_vfs_bucket_sample b){
    port_xbox_vfs_bucket_delta d={11,-22,33,-44,55},before=d;
    assert(!port_xbox_vfs_bucket_change(e,a,b,d));assert(!memcmp(&d,&before,sizeof(d)));++denials;
}
int main(){
    enum{N=128};state_t s[N]={};
    for(unsigned i=0;i<100000u;++i){unsigned j=next()%N,choice=next()%8u;
       if(!s[j].live||choice<4u)apply(s,N,j,PB_ADD,0);
       else if(choice==4u)apply(s,N,j,PB_PRUNE,next()%(s[j].entries+1u));
       else if(choice==5u&&s[j].entries)apply(s,N,j,PB_REMOVE_ONE,1);
       else if(!s[j].entries)apply(s,N,j,PB_RELEASE_EMPTY,0);
       else apply(s,N,j,PB_PRUNE,0);
    }
    for(unsigned i=0;i<N;++i)if(s[i].live){apply(s,N,i,PB_PRUNE,s[i].entries);apply(s,N,i,PB_RELEASE_EMPTY,0);}
    bad(PB_ADD,{0,4},{2,76});bad(PB_ADD,{0,0},{1,76});bad(PB_ADD,{0,0},{2,48});
    bad(PB_ADD,{2,76},{3,92});bad(PB_ADD,{16,76},{17,124});bad(PB_ADD,{2,76},{4,76});
    bad(PB_PRUNE,{2,76},{3,76});bad(PB_PRUNE,{2,76},{1,60});bad(PB_PRUNE,{0,0},{0,0});
    bad(PB_REMOVE_ONE,{3,76},{1,76});bad(PB_REMOVE_ONE,{1,76},{0,0});
    bad(PB_RELEASE_EMPTY,{2,76},{0,0});bad(PB_RELEASE_EMPTY,{1,76},{1,76});
    bad(PB_ADD,{0,0},{2,65});bad(PB_ADD,{0x40000000u,76},{2,76});bad(PB_ADD,{0,0},{2,0x04000004u});
    printf("PASS VFS bucket metadata %u valid events, %u untouched invalid outputs, all totals zero\n",calls,denials);return 0;
}
