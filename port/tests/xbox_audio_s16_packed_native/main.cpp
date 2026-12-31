// Detached numeric SIMD parity/CPU timing. No sound device or media.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <string.h>
#include "xbox_audio_s16_packed.h"
enum{CAP=1024,G=16,ITER=1024};
struct profile_t {uint32_t scalar_calls,packed_calls,scalar_words,packed_words,verified,scalar_lo,scalar_hi,packed_lo,packed_hi;};
struct receipt_t {
    uint32_t magic[4],version,size,seq,status,checks,hold,cases,words,guards,x87,
       frequency_lo,frequency_hi,profiles,reserved;
    profile_t profile[2];
};
static_assert(sizeof(receipt_t)==144,"S16 fixture ABI");
extern "C" {alignas(16) volatile receipt_t duke_audio_s16_native={
 {0x454b5544,0x36315341,0x31445541,0x54504352},1,sizeof(receipt_t)};}
static volatile receipt_t&r=duke_audio_s16_native;
alignas(16) static float input[CAP+2*G],saved[CAP+2*G];
alignas(16) static int16_t output[CAP+2*G],reference[CAP];
static uint32_t state=0x65c3a7d1u;
static bool ck(bool v){if(!v){r.hold=r.checks+1;return false;}++r.checks;return true;}
static uint32_t rnd(){state=state*1664525u+1013904223u;return state;}
static float from_bits(uint32_t bits){float v;memcpy(&v,&bits,4);return v;}
static uint32_t bits(float v){uint32_t b;memcpy(&b,&v,4);return b;}
static float clamp(float v){const float a=v>-1.f?v:-1.f;return a<1.f?a:1.f;}
static int16_t oracle(float v){
    const uint32_t u=bits(v),e=(u>>23)&255u,m=u&0x7fffffu;
    uint32_t mag=0;
    if(e){const unsigned shift=135u-e;if(shift<32)mag=(0x800000u|m)>>shift;}
    if(u&0x80000000u)return (int16_t)-(int32_t)mag;
    return (int16_t)(mag>=32767u?32767u:mag);
}
static bool probe_x87(){
    float v=0;__asm__ volatile("fld1; fld1; faddp; fstps %0":"=m"(v)::"st","memory");
    if(!ck(v==2.f))return false;++r.x87;return true;
}
static bool check(unsigned n,unsigned si,unsigned di){
    if(!ck(n<=CAP&&si<4&&di<8))return false;
    memcpy(saved,input,sizeof(input));
    for(auto &x:output)x=0x5a5a;
    port_xbox_audio_s16_packed(input+G+si,output+G+di,n);
    if(!probe_x87()||!ck(!memcmp(input,saved,sizeof(input))))return false;
    for(unsigned i=0;i<sizeof(output)/sizeof(*output);++i){
        if(i<G+di||i>=G+di+n){if(!ck(output[i]==0x5a5a))return false;++r.guards;}
        else{const float v=input[G+si+i-G-di];uint32_t e=(bits(v)>>23)&255u;
            if(!ck(e<=127u&&(e!=127u||!(bits(v)&0x7fffffu))))return false;
            const int16_t x=oracle(v);
            if(!ck(port_xbox_audio_s16_scalar(v)==x&&output[i]==x))return false;++r.words;}
    }
    ++r.cases;return true;
}
static void fill(){for(auto &v:input)v=clamp(from_bits(rnd()));}
static bool push(uint32_t raw,unsigned &n){
    input[G+n++]=clamp(from_bits(raw));
    if(n!=CAP)return true;
    if(!check(n,0,0))return false;n=0;return true;
}
static bool parity(){
    for(unsigned n=0;n<=CAP;++n){fill();if(!check(n,n&3u,(n*3u)&7u))return false;}
    const unsigned lengths[]={0,1,2,3,4,5,6,7,8,9,15,16,17,1021,1022,1023,1024};
    for(unsigned si=0;si<4;++si)for(unsigned di=0;di<8;++di)
        for(unsigned n:lengths){fill();if(!check(n,si,di))return false;}
    unsigned n=0;
    for(int i=-32768;i<=32768;++i){
        const uint32_t u=bits((float)i*(1.f/32768.f));
        if(!push(u-1u,n)||!push(u,n)||!push(u+1u,n))return false;
    }
    for(unsigned i=0;i<1048576u;++i)if(!push(rnd(),n))return false;
    return (!n||check(n,0,0))&&ck(r.cases==2786&&r.words==1903843&&r.guards==1038173&&r.x87==2786);
}
extern "C" __attribute__((noinline)) void duke_audio_s16_scalar_kernel(const float*in,int16_t*out,size_t n){
    for(size_t i=0;i<n;++i)out[i]=port_xbox_audio_s16_scalar(in[i]);
}
extern "C" __attribute__((noinline)) void duke_audio_s16_packed_kernel(const float*in,int16_t*out,size_t n){
    port_xbox_audio_s16_packed(in,out,n);
}
static bool timing(unsigned profile){
    auto&p=r.profile[profile];uint64_t ticks[2]={};
    for(unsigned i=0;i<CAP;++i){
        const float v=profile?from_bits(rnd()):((float)((int)(rnd()&65535u)-32768)+0.25f)*(1.f/32768.f);
        input[G+i]=clamp(v);reference[i]=oracle(input[G+i]);
    }
    for(unsigned arm=0;arm<4;++arm){
        const bool packed=arm==1||arm==2;const unsigned k=packed?1u:0u;
        memset(output,0,sizeof(output));
        const uint64_t start=KeQueryPerformanceCounter();
        if(packed)for(unsigned j=0;j<ITER;++j){
            duke_audio_s16_packed_kernel(input+G,output+G,CAP);__asm__ volatile("":::"memory");
        }else for(unsigned j=0;j<ITER;++j){
            duke_audio_s16_scalar_kernel(input+G,output+G,CAP);__asm__ volatile("":::"memory");
        }
        const uint64_t end=KeQueryPerformanceCounter();
        if(!ck(end>=start&&end-start<=UINT64_MAX-ticks[k]))return false;ticks[k]+=end-start;
        if(!ck(!memcmp(reference,output+G,sizeof(reference))))return false;
        float a=0;__asm__ volatile("fld1; fld1; faddp; fstps %0":"=m"(a)::"st","memory");
        if(!ck(a==2.f))return false;
        for(unsigned j=0;j<G;++j)if(!ck(output[j]==0&&output[G+CAP+j]==0))return false;
        if(packed){p.packed_calls+=ITER;p.packed_words+=ITER*CAP;}
        else {p.scalar_calls+=ITER;p.scalar_words+=ITER*CAP;}
        p.verified+=CAP;
        p.scalar_lo=(uint32_t)ticks[0];p.scalar_hi=(uint32_t)(ticks[0]>>32);
        p.packed_lo=(uint32_t)ticks[1];p.packed_hi=(uint32_t)(ticks[1]>>32);
    }
    if(!ck(ticks[0]&&ticks[1]&&p.scalar_calls==2*ITER&&p.packed_calls==2*ITER&&
           p.scalar_words==2*ITER*CAP&&p.packed_words==2*ITER*CAP&&p.verified==4*CAP))return false;
    ++r.profiles;return true;
}
int main(){
    r.status=3;const uint64_t f=KeQueryPerformanceFrequency();
    r.frequency_lo=(uint32_t)f;r.frequency_hi=(uint32_t)(f>>32);
    bool ok=ck(f!=0)&&parity()&&timing(0)&&timing(1)&&ck(r.profiles==2);
    r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
