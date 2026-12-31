// Detached ordinary memory-copy parity/timing, no game, media or I/O.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <string.h>
extern "C" void *duke_copy_old(void *,const void *,unsigned);
extern "C" void *duke_copy_blocks(void *,const void *,unsigned);
typedef void *(*copy_fn)(void *,const void *,unsigned);
static const copy_fn fns[]={duke_copy_old,duke_copy_blocks};
enum{MAXN=262144,G=32,CAP=MAXN*2+3*G+8};
struct row_t {
    uint32_t profile,n,reps,gap,bytes_per_arm,calls[2],ticks[2][2],verified;
};
struct receipt_t {
    uint32_t magic[4],version,size,seq,status,checks,hold,rows,frequency_lo,frequency_hi;
    row_t row[48];
};
static_assert(sizeof(row_t)==48&&sizeof(receipt_t)==2356,"copy timing ABI");
extern "C" {alignas(16) volatile receipt_t duke_cpu_copy_native={
    {0x454b5544,0x59504f43,0x4b4c4243,0x54504352},1,sizeof(receipt_t)};}
static volatile receipt_t &r=duke_cpu_copy_native;
alignas(16) static unsigned char data[CAP],before[CAP],expected[CAP];
static uint32_t rng=0x2de95c41u;
static unsigned char draw(){rng=rng*1664525u+1013904223u;return (unsigned char)(rng>>24);}
static bool ck(bool b){if(!b){r.hold=r.checks+1;return false;}++r.checks;return true;}
static bool row(unsigned profile,unsigned n,volatile row_t &z){
    const unsigned src=G+1;
    const unsigned gap=profile==0?n+G+2:profile==1?1u:17u;
    const unsigned dst=src+gap,len=dst+n+G;
    if(!ck(n&&n<=MAXN&&len<=CAP))return false;
    for(unsigned i=0;i<len;++i)before[i]=draw();
    // Each iteration copies src->dst then dst->src. First interval is
    // restored exactly; only destination-exclusive bytes become src bytes.
    for(unsigned i=0;i<len;++i)
        expected[i]=i>=dst&&i-dst<n&&i-src>=n?before[src+i-dst]:before[i];
    const unsigned reps=524288u/n<2u?2u:524288u/n>32768u?32768u:524288u/n;
    z.profile=profile;z.n=n;z.reps=reps;z.gap=gap;z.bytes_per_arm=2*n*reps;
    uint64_t ticks[2]={};
    const unsigned order[]={0,1,1,0};
    for(unsigned k:order){
        memcpy(data,before,len);
        const copy_fn fn=fns[k];
        unsigned calls=0;
        const uint64_t a=KeQueryPerformanceCounter();
        for(unsigned j=0;j<reps;++j){
            calls+=(fn(data+dst,data+src,n)==data+dst);
            calls+=(fn(data+src,data+dst,n)==data+src);
            __asm__ volatile("":::"memory");
        }
        const uint64_t b=KeQueryPerformanceCounter();
        if(!ck(b>=a&&b-a<=UINT64_MAX-ticks[k])||!ck(calls==2*reps))return false;
        ticks[k]+=b-a;z.calls[k]+=calls;
        for(unsigned i=0;i<len;++i)if(!ck(data[i]==expected[i]))return false;
        z.verified+=len;
        z.ticks[k][0]=(uint32_t)ticks[k];z.ticks[k][1]=(uint32_t)(ticks[k]>>32);
    }
    if(!ck(ticks[0]&&ticks[1]&&z.calls[0]==4*reps&&z.calls[1]==4*reps&&z.verified==4*len))return false;
    ++r.rows;return true;
}
int main(){
    r.status=3;const uint64_t f=KeQueryPerformanceFrequency();
    r.frequency_lo=(uint32_t)f;r.frequency_hi=(uint32_t)(f>>32);
    bool ok=ck(f!=0);
    const unsigned sizes[]={1,3,4,7,15,16,17,31,32,33,64,256,1024,4096,65536,262144};
    for(unsigned p=0;p<3&&ok;++p)for(unsigned i=0;i<16&&ok;++i)
        ok=row(p,sizes[i],r.row[p*16+i]);
    if(ok)ok=ck(r.rows==48);
    r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
