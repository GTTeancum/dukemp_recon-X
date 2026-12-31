#include "xbox_rend_cache_measure.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks=0;
static void ck(bool ok){++checks;if(!ok){printf("HOLD %u\n",checks);exit(1);}}
static uint32_t rand_word=0x5f8e22u;
static uint32_t rng(){rand_word=rand_word*1664525u+1013904223u;return rand_word;}
static void same(const port_rend_cache_measure_t &a,const port_rend_cache_measure_t &b){ck(!memcmp(&a,&b,sizeof a));}
int main(){
    port_rend_cache_measure_t s={};ck(port_rend_cache_init_sample(s,31,32));
    ck(port_rend_cache_range_sample(s,31,0,31,32,true));ck(s.peak_rounded==32&&s.used==32);
    ck(port_rend_cache_range_sample(s,31,32,0,32,false));ck(s.exceeded==1);
    ck(port_rend_cache_reset_sample(s,31,32,true));ck(s.pending_growth==1&&s.last_frame_peak==32);
    port_rend_cache_measure_t before=s;ck(!port_rend_cache_range_sample(s,31,0,1,8,true));same(s,before);
    ck(!port_rend_cache_growth_sample(s,47,48));same(s,before);
    ck(port_rend_cache_growth_sample(s,46,48));ck(s.capacity==46&&s.backing==48&&!s.pending_growth);
    ck(port_rend_cache_range_sample(s,46,0,1,8,true));
    ck(port_rend_cache_range_sample(s,46,8,9,24,true));
    ck(port_rend_cache_range_sample(s,46,24,23,24,false));
    ck(port_rend_cache_range_sample(s,46,24,1,32,true));ck(s.exceeded==1);
    ck(port_rend_cache_close_sample(s));ck(!s.live&&s.creates==s.closes);
    ck(port_rend_cache_init_sample(s,262144,266208));
    uint32_t cap=262144,used=0,peak=0,frame_peak=0,last=0,a=4,b=2,resets=1,growths=1;
    // a=4 before current cycle (31,1,9,1); b=2 (odd exhausted and oversized).
    ck(s.accepted==a&&s.rejected==b&&s.resets==resets&&s.growths==growths);
    bool exceeded=false;unsigned events=0;
    for(unsigned frame=0;frame<1024;++frame){
        unsigned steps=1u+(rng()>>27);
        for(unsigned i=0;i<steps;++i){
            uint32_t raw=(rng()>>16)%3000u;
            bool fit=uint64_t(used)+raw<=cap;
            uint32_t next=fit?used+((raw+7)/8)*8:used;
            ck(port_rend_cache_range_sample(s,cap,used,raw,next,fit));++events;
            if(fit){++a;used=next;if(used>peak)peak=used;if(used>frame_peak)frame_peak=used;}
            else{++b;exceeded=true;}
            ck(s.accepted==a&&s.rejected==b&&s.used==used&&s.peak_rounded==peak&&s.frame_peak==frame_peak&&s.exceeded==uint32_t(exceeded));
        }
        if(frame==0){
            // Exact oversized request triggers real source growth model once.
            uint32_t raw=cap+1;ck(port_rend_cache_range_sample(s,cap,used,raw,used,false));++events;++b;exceeded=true;
        }
        ck(port_rend_cache_reset_sample(s,cap,used,exceeded));++resets;last=frame_peak;used=frame_peak=0;
        ck(s.resets==resets&&s.last_frame_peak==last&&s.used==0&&s.pending_growth==uint32_t(exceeded));
        if(exceeded){cap=cap*3/2;ck(port_rend_cache_growth_sample(s,cap,cap+16));++growths;exceeded=false;}
        ck(s.capacity==cap&&s.growths==growths&&s.peak_rounded==peak);
    }
    before=s;
    ck(!port_rend_cache_range_sample(s,cap+1,0,1,8,true));same(s,before);
    ck(!port_rend_cache_range_sample(s,cap,8,1,16,true));same(s,before);
    ck(!port_rend_cache_range_sample(s,cap,0,1,9,true));same(s,before);
    ck(!port_rend_cache_range_sample(s,cap,0,1,0,false));same(s,before);
    ck(!port_rend_cache_range_sample(s,cap,0,0x80000000u,0,false));same(s,before);
    ck(!port_rend_cache_reset_sample(s,cap,0,true));same(s,before);
    ck(!port_rend_cache_growth_sample(s,cap*3u/2u,cap*3u/2u+16u));same(s,before);
    ck(!port_rend_cache_init_sample(s,cap,cap));same(s,before);
    ck(port_rend_cache_close_sample(s));ck(s.creates==s.closes&&s.creates==2&&s.peak_rounded==peak);before=s;
    ck(!port_rend_cache_close_sample(s));same(s,before);
    printf("PASS %u checks %u synthetic range events, peak=%u capacity=%u growths=%u resets=%u\n",checks,events,peak,cap,growths,resets);
    return 0;
}
