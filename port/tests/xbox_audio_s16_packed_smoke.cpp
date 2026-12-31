// Synthetic scalar conversion only: no audio playback, media, or device.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "xbox_audio_s16_packed.h"
namespace {
enum{CAP=1024,G=16};
alignas(16) static float input[CAP+2*G],saved[CAP+2*G];
alignas(16) static int16_t output[CAP+2*G];
static uint32_t state=0x65c3a7d1u;
static uint32_t words,cases,guards,x87checks;
static uint32_t rnd(){state=state*1664525u+1013904223u;return state;}
static float value(uint32_t bits){float v;memcpy(&v,&bits,4);return v;}
static uint32_t bits(float v){uint32_t b;memcpy(&b,&v,4);return b;}
static float clamp(float v) {
    // Exact existing SDL_min(SDL_max(v,-1),1) comparison order.
    const float a=v>-1.f?v:-1.f;
    return a<1.f?a:1.f;
}
static int16_t oracle(float v) {
    // IEEE binary32 magnitude * 2^15, truncate via integer shift.
    const uint32_t u=bits(v),e=(u>>23)&255u,m=u&0x7fffffu;
    assert(e<=127u&&(!(e==127u)||!m));
    uint32_t mag=0;
    if(e){const unsigned shift=135u-e;if(shift<32)mag=(0x800000u|m)>>shift;}
    if(u&0x80000000u)return (int16_t)-(int32_t)mag;
    return (int16_t)(mag>=32767u?32767u:mag);
}
static void probe_x87(){
    float v=0;
    __asm__ volatile("fld1; fld1; faddp; fstps %0":"=m"(v)::"st","memory");
    assert(v==2.f);++x87checks;
}
static void check(unsigned n,unsigned si,unsigned di){
    assert(n<=CAP&&si<4&&di<8);
    memcpy(saved,input,sizeof(input));
    for(auto &x:output)x=0x5a5a;
    port_xbox_audio_s16_packed(input+G+si,output+G+di,n);
    probe_x87();
    assert(!memcmp(input,saved,sizeof(input)));
    for(unsigned i=0;i<sizeof(output)/sizeof(*output);++i) {
        if(i<G+di||i>=G+di+n){assert(output[i]==0x5a5a);++guards;}
        else {float v=input[G+si+i-G-di];int16_t expected=oracle(v);
            assert(port_xbox_audio_s16_scalar(v)==expected&&output[i]==expected);++words;}
    }
    ++cases;
}
static void fill(unsigned si,unsigned n) {
    for(unsigned i=0;i<sizeof(input)/sizeof(*input);++i)input[i]=clamp(value(rnd()));
    assert(n<=CAP&&si<4);
}
static void push_batch(uint32_t raw,unsigned &n) {
    input[G+n++]=clamp(value(raw));
    if(n==CAP){check(n,0,0);n=0;}
}
}
int main(){
    for(unsigned n=0;n<=CAP;++n){unsigned si=n&3u,di=(n*3u)&7u;fill(si,n);check(n,si,di);}
    const unsigned lengths[]={0,1,2,3,4,5,6,7,8,9,15,16,17,1021,1022,1023,1024};
    for(unsigned si=0;si<4;++si)for(unsigned di=0;di<8;++di)for(unsigned n:lengths){fill(si,n);check(n,si,di);}
    unsigned n=0;
    for(int i=-32768;i<=32768;++i){
        const uint32_t u=bits((float)i*(1.f/32768.f));
        push_batch(u-1u,n);push_batch(u,n);push_batch(u+1u,n);
    }
    for(unsigned i=0;i<1048576u;++i)push_batch(rnd(),n);
    if(n)check(n,0,0);
    printf("PASS %u cases, %u exact S16 values, %u guard words, %u x87 checks\n",cases,words,guards,x87checks);
}
