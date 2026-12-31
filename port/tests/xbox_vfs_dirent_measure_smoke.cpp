#include "xbox_vfs_dirent_measure.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static uint32_t checks=0;
static void ck(bool b) { ++checks; if(!b){printf("HOLD %u\n",checks);exit(1);} }
struct sample { int len; uint32_t usable; bool live; };
static uint32_t rng=12345u;
static uint32_t random_word(){rng=rng*1664525u+1013904223u;return rng;}
static uint32_t mock_usable(int len,unsigned extra=0) {
    uint32_t n=16u+(uint32_t)len;
    uint32_t chunks=16u*((n+4u+15u)/16u);
    return chunks-4u+16u*extra;
}
static void independent(const port_vfs_dirent_measure_t &s,const sample *a,unsigned n) {
    uint64_t live=0,request=0,usable=0,eligible=0,eusable=0,slots[16]={};
    for(unsigned i=0;i<n;++i)if(a[i].live){
        ++live;request+=16u+a[i].len;usable+=a[i].usable;
        // Prefix16: lengths ending 13,14,15,0 mod16 trigger one extra
        // allocator class, up through original request256.
        int mod=a[i].len%16;
        if(a[i].len<=240&&(mod==0||mod>=13)){
            ++eligible;eusable+=a[i].usable;
            unsigned z=(unsigned)(a[i].len+15)/16;
            ++slots[z];
        }
    }
    ck(s.live==live && s.requested==request && s.usable==usable);
    ck(s.eligible==eligible && s.eligible_usable==eusable);
    for(unsigned i=0;i<16;++i)ck(s.by_slot[i]==slots[i]);
    ck(s.allocs-s.frees==live);ck(port_vfs_dirent_measure_valid(s));
}
static void reject(port_vfs_dirent_measure_t &s,int l,uint32_t z,bool a,bool add){
    port_vfs_dirent_measure_t before=s;
    ck(!port_vfs_dirent_measure_change(s,l,z,a,add));ck(!memcmp(&s,&before,sizeof s));
}
int main(){
    port_vfs_dirent_measure_t s={};sample x[512]={};uint32_t changes=0;
    for(int l=1;l<=300;++l){
        x[l-1].len=l;x[l-1].usable=mock_usable(l);x[l-1].live=true;
        ck(port_vfs_dirent_measure_change(s,l,x[l-1].usable,true,true));++changes;
    }
    independent(s,x,512);
    for(int l=300;l>0;--l){ck(port_vfs_dirent_measure_change(s,l,x[l-1].usable,true,false));x[l-1].live=false;++changes;}
    independent(s,x,512);
    for(unsigned i=0;i<50000;++i){
        unsigned j=(random_word()>>16)&511u;sample &v=x[j];
        if(v.live){ck(port_vfs_dirent_measure_change(s,v.len,v.usable,true,false));v.live=false;}
        else{v.len=1+(int)((random_word()>>16)%300u);v.usable=mock_usable(v.len,(random_word()>>20)&1u);v.live=true;
             ck(port_vfs_dirent_measure_change(s,v.len,v.usable,true,true));}
        ++changes;if(i%37u==0)independent(s,x,512);
    }
    for(unsigned i=0;i<512;++i)if(x[i].live){ck(port_vfs_dirent_measure_change(s,x[i].len,x[i].usable,true,false));x[i].live=false;++changes;}
    independent(s,x,512);ck(s.allocs==s.frees);
    reject(s,0,28,true,true);reject(s,-1,28,true,true);
    reject(s,1,16,true,true);reject(s,13,32,true,true);
    reject(s,1,28,false,true);reject(s,13,44,true,false);
    reject(s,0x7fffffff,0xffffffffu,true,true);
    port_vfs_dirent_measure_t over=s;over.allocs=over.frees=0xffffffffu;
    reject(over,1,28,true,true);
    port_vfs_dirent_measure_t bad=s;bad.by_slot[3]=1;
    reject(bad,1,28,true,true);
    port_vfs_dirent_model_t m={};ck(!port_vfs_dirent_measure_model(bad,m));
    port_vfs_dirent_measure_t tiny={};
    for(unsigned i=0;i<23459u;++i)ck(port_vfs_dirent_measure_change(tiny,1+i%2u,28,true,true));
    ck(port_vfs_dirent_measure_model(tiny,m));ck(!m.positive_class_delta&&!m.blocks&&!tiny.eligible);
    port_vfs_dirent_measure_t dense={};
    for(unsigned i=0;i<4096u;++i)ck(port_vfs_dirent_measure_change(dense,13,44,true,true));
    ck(port_vfs_dirent_measure_model(dense,m));
    ck(m.blocks==34&&m.old_minimum==196608u&&m.observed_regular_chunks==196608u&&m.ideal_class_owner==139808u&&m.positive_class_delta==56800u);
    for(unsigned i=4096u;i<5000u;++i)ck(port_vfs_dirent_measure_change(dense,16,44,true,true));
    ck(port_vfs_dirent_measure_model(dense,m));
    ck(m.blocks==41&&m.old_minimum==240000u&&m.observed_regular_chunks==240000u&&m.ideal_class_owner==168592u&&m.positive_class_delta==71408u);
    // One large class cannot justify its own sparse page. Separate from dense.
    ck(port_vfs_dirent_measure_change(dense,240,268,true,true));
    ck(port_vfs_dirent_measure_model(dense,m));
    ck(m.blocks==42&&m.positive_classes==1&&m.positive_class_delta==71408u);
    printf("PASS %u checks, %u actual metadata transitions, 23459 tiny names no candidate, model 4096->56800B/5000->71408B ideal positive class delta (not physical)\n",checks,changes);
    return 0;
}
