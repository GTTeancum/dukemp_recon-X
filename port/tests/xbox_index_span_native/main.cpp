// Detached real target CPU index span parity/cost; no renderer or game.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <string.h>
typedef struct duke_gl1_index_span_t {uint32_t first,count;} duke_gl1_index_span_t;
static_assert(sizeof(duke_gl1_index_span_t)==8,"exact span ABI");
extern "C" int duke_index_c_scalar(const void *,uint32_t,duke_gl1_index_span_t *);
extern "C" int duke_index_c_packed(const void *,uint32_t,duke_gl1_index_span_t *);
extern "C" int duke_index_cpp_scalar(const void *,uint32_t,duke_gl1_index_span_t *);
extern "C" int duke_index_cpp_packed(const void *,uint32_t,duke_gl1_index_span_t *);
typedef int (*scan)(const void *,uint32_t,duke_gl1_index_span_t *);
static const scan scans[]={duke_index_c_scalar,duke_index_c_packed,duke_index_cpp_scalar,duke_index_cpp_packed};
enum{MAXN=262144,G=16};
struct row_t {
    uint32_t profile,n,reps,first,count,calls;
    uint32_t ticks[4][2];
};
struct receipt_t {
    uint32_t magic[4],version,size,seq,status,checks,hold,rows,frequency_lo,frequency_hi;
    row_t row[32];
};
static_assert(sizeof(row_t)==56&&sizeof(receipt_t)==1844,"index span timing ABI");
extern "C" {alignas(16) volatile receipt_t duke_index_native={
    {0x454b5544,0x4e505349,0x314c4758,0x54504352},1,sizeof(receipt_t)};}
static volatile receipt_t&r=duke_index_native;
static unsigned char data[MAXN*2+2*G+8],saved[sizeof(data)];
static uint32_t rng=0x47a9cd13u;
static uint32_t rnd(){rng=rng*1664525u+1013904223u;return rng;}
static bool ck(bool v){if(!v){r.hold=r.checks+1;return false;}++r.checks;return true;}
static bool probe(){float v=0;__asm__ volatile("fld1; fld1; faddp; fstps %0":"=m"(v)::"st","memory");return ck(v==2.f);}
static bool one(unsigned profile,unsigned n,volatile row_t&z){
    const unsigned bytes=G+1+2*n+G;memset(data,0x71,bytes);
    unsigned char*p=data+G+1;
    uint32_t lo=65535u,hi=0;
    for(unsigned i=0;i<n;++i){
        const uint32_t x=profile?(i*17u)&65535u:rnd()&65535u;
        p[i*2]=(unsigned char)x;p[i*2+1]=(unsigned char)(x>>8);
        if(x<lo)lo=x;if(x>hi)hi=x;
    }
    memcpy(saved,data,bytes);
    z.profile=profile;z.n=n;z.first=lo;z.count=hi-lo+1;
    unsigned reps=524288u/n;if(reps>32768)reps=32768;if(reps<2)reps=2;
    z.reps=reps;uint64_t ticks[4]={};
    duke_gl1_index_span_t out={};
    for(unsigned k=0;k<4;++k)if(!ck(scans[k](p,n,&out)&&out.first==lo&&out.count==hi-lo+1)||!probe())return false;
    const unsigned order[]={0,1,1,0,2,3,3,2};
    for(unsigned k:order){
        uint32_t sum=0,ok=0;const scan fn=scans[k];
        const uint64_t a=KeQueryPerformanceCounter();
        for(unsigned j=0;j<reps;++j){
            ok+=(uint32_t)fn(p,n,&out);sum+=out.first^out.count;__asm__ volatile("":::"memory");
        }
        const uint64_t b=KeQueryPerformanceCounter();
        if(!ck(b>=a&&b-a<=UINT64_MAX-ticks[k]))return false;ticks[k]+=b-a;
        if(!ck(ok==reps&&sum==(lo^(hi-lo+1u))*reps&&out.first==lo&&out.count==hi-lo+1u&&!memcmp(data,saved,bytes))||!probe())return false;
        z.calls+=ok;z.ticks[k][0]=(uint32_t)ticks[k];z.ticks[k][1]=(uint32_t)(ticks[k]>>32);
    }
    if(!ck(z.calls==reps*8&&ticks[0]&&ticks[1]&&ticks[2]&&ticks[3]))return false;
    ++r.rows;return true;
}
int main(){
    r.status=3;const uint64_t f=KeQueryPerformanceFrequency();
    r.frequency_lo=(uint32_t)f;r.frequency_hi=(uint32_t)(f>>32);
    bool ok=ck(f!=0);
    const unsigned sizes[]={3,6,12,24,31,32,33,48,64,96,128,256,1024,4096,65536,262144};
    for(unsigned profile=0;profile<2&&ok;++profile)
        for(unsigned i=0;i<16&&ok;++i)ok=one(profile,sizes[i],r.row[profile*16+i]);
    if(ok)ok=ck(r.rows==32);
    r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
