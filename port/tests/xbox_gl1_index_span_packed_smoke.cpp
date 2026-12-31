// Synthetic little-endian index extents only; no game or GPU.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "xbox_gl1_index_span.h"
namespace {
enum{MAXN=262144,G=16};
static unsigned char data[MAXN*2+2*G+8],saved[sizeof(data)];
static uint32_t state=0x3a91e627u;
static uint64_t words,guard_bytes;
static uint32_t cases,rejects,x87;
static uint32_t rnd(){state=state*1664525u+1013904223u;return state;}
static uint32_t pattern(unsigned i,unsigned n,unsigned kind){
    switch(kind) {
    case 0:return rnd()&65535u;
    case 1:return (i*73u)&65535u;
    case 2:return ((n-1u-i)*97u)&65535u;
    case 3:return (i&1u)?65535u:0u;
    case 4:return 32768u;
    case 5:return 32767u;
    default:return kind==6?0u:65535u;
    }
}
static void probe(){
    float v=0;__asm__ volatile("fld1; fld1; faddp; fstps %0":"=m"(v)::"st","memory");
    assert(v==2.f);++x87;
}
static void one(unsigned n,unsigned offset,unsigned kind){
    assert(n&&n<=MAXN&&offset<8);
    size_t bytes=G+offset+n*2u+G;
    memset(data,0x79,bytes);
    unsigned char*p=data+G+offset;
    uint32_t lo=65535u,hi=0;
    for(unsigned i=0;i<n;++i){
        uint32_t v=pattern(i,n,kind);
        p[2u*i]=(unsigned char)v;p[2u*i+1]=(unsigned char)(v>>8);
        if(v<lo)lo=v;if(v>hi)hi=v;
    }
    memcpy(saved,data,bytes);
    struct box {uint32_t a;duke_gl1_index_span_t span;uint32_t b;} out={0xbeef1234u,{0x12345678u,0x87654321u},0x5678aaaau};
    assert(duke_gl1_index_span(p,n,&out.span)&&out.span.first==lo&&out.span.count==hi-lo+1u);
    assert(out.a==0xbeef1234u&&out.b==0x5678aaaau&&!memcmp(data,saved,bytes));
    probe();words+=n;guard_bytes+=bytes;++cases;
}
static void bad(const void *p,uint32_t n,bool nullout=false){
    duke_gl1_index_span_t out={17,19};
    assert(!duke_gl1_index_span(p,n,nullout?nullptr:&out)&&out.first==17&&out.count==19);
    ++rejects;
}
static void alias(){
    struct box{duke_gl1_index_span_t span;unsigned char rest[56];} b={};
    static_assert(sizeof(box)==64,"exact alias buffer");
    unsigned char *p=(unsigned char*)&b;
    uint32_t lo=65535u,hi=0;
    for(unsigned i=0;i<32;++i){uint32_t v=(i*1733u+32740u)&65535u;
        p[i*2]=(unsigned char)v;p[i*2+1]=(unsigned char)(v>>8);
        if(v<lo)lo=v;if(v>hi)hi=v;}
    unsigned char old[56];memcpy(old,b.rest,sizeof(old));
    assert(duke_gl1_index_span(&b,32,&b.span)&&b.span.first==lo&&b.span.count==hi-lo+1);
    assert(!memcmp(old,b.rest,sizeof(old)));probe();words+=32;guard_bytes+=sizeof(old);++cases;
}
}
int main(){
    for(unsigned n=1;n<=256;++n)for(unsigned off=0;off<8;++off)for(unsigned k=0;k<3;++k)one(n,off,k);
    const unsigned sizes[]={1,2,3,4,7,8,15,16,17,31,32,33,63,64,65,255,256,257,1023,1024,1025,4095,4096,4097,65535,65536,65537,262143,262144};
    for(unsigned n:sizes)for(unsigned off=0;off<8;++off)for(unsigned k=0;k<8;++k)one(n,off,k);
    bad(nullptr,1);bad(data,0);bad(data,MAXN+1);bad(data,UINT32_MAX);
    bad(data,1,true);bad((const void*)(UINTPTR_MAX-3u),2);
#if defined(DUKEMP_XBOX_GL1_INDEX_SPAN_PACKED) && DUKEMP_XBOX_GL1_INDEX_SPAN_PACKED
    uint32_t lo=17,hi=19;
    assert(!duke_gl1_index_span_packed4(data,0,&lo,&hi));++rejects;
    assert(!duke_gl1_index_span_packed4(data,3,&lo,&hi));++rejects;
    assert(!duke_gl1_index_span_packed4(data,5,&lo,&hi));++rejects;
    assert(!duke_gl1_index_span_packed4(data,MAXN+4,&lo,&hi));++rejects;
    assert(!duke_gl1_index_span_packed4(nullptr,4,&lo,&hi));++rejects;
    assert(!duke_gl1_index_span_packed4(data,4,nullptr,&hi));++rejects;
    assert(!duke_gl1_index_span_packed4(data,4,&lo,nullptr));++rejects;
    assert(!duke_gl1_index_span_packed4(data,4,&lo,&lo));++rejects;
    assert(!duke_gl1_index_span_packed4((const unsigned char*)(UINTPTR_MAX-7u),4,&lo,&hi));++rejects;
    assert(lo==17&&hi==19);
#endif
    alias();
    printf("PASS %u spans, %llu exact words, %llu immutable backing bytes, %u rejects, %u x87 checks\n",
      cases,(unsigned long long)words,(unsigned long long)guard_bytes,rejects,x87);
}
