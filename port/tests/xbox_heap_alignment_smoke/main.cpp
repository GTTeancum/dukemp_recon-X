#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#ifndef EXPECT_16
#error fixture mode required
#endif
extern "C" size_t dlmalloc_usable_size(void *p);
extern "C" void *aligned_alloc(size_t alignment,size_t size);
extern "C" {
volatile uint32_t duke_heap_alignment_receipt[32]={0x454b5544,0x50414548,0x314e4c41,0x54504352,1,128,0,0,EXPECT_16};
}
typedef float floats_t __attribute__((vector_size(16),aligned(4)));
struct spheres_t{floats_t x,y,z,radius;unsigned short index[4];};
static_assert(alignof(spheres_t)==16 && sizeof(spheres_t)==80 && offsetof(spheres_t,z)==32,"actual target aggregate layout");
static unsigned char byte_at(unsigned i,size_t j){return (unsigned char)(i*31u+j*7u+3u);}
static bool sample(void*p,size_t n){
    if(!p||((uintptr_t)p&7u))return false;
    size_t u=dlmalloc_usable_size(p);if(u<n)return false;
    ++duke_heap_alignment_receipt[13];duke_heap_alignment_receipt[19]+=(uint32_t)n;duke_heap_alignment_receipt[20]+=(uint32_t)u;
    if((uintptr_t)p&15u){++duke_heap_alignment_receipt[15];if(EXPECT_16)return false;}
    else ++duke_heap_alignment_receipt[14];
    return true;
}
static void release(void*p){if(p){free(p);++duke_heap_alignment_receipt[23];}}
static void peak(void*const*p,const size_t*n,unsigned count){
    uint32_t req=0,usable=0;for(unsigned i=0;i<count;i++)if(p[i]){req+=(uint32_t)n[i];usable+=(uint32_t)dlmalloc_usable_size(p[i]);}
    if(req>duke_heap_alignment_receipt[21])duke_heap_alignment_receipt[21]=req;
    if(usable>duke_heap_alignment_receipt[22])duke_heap_alignment_receipt[22]=usable;
}
static int check(){
    enum{N=48,V=16};void*p[N]={};size_t n[N]={};spheres_t*v[V]={};void*a=nullptr,*b=nullptr;
    int err=0;
    for(unsigned i=0;i<N;i++){
        size_t sz=1+(i*29u)%997u;
        if(i&1u){n[i]=sz*3; p[i]=calloc(3,sz);++duke_heap_alignment_receipt[10];if(!sample(p[i],n[i])){err=1;goto cleanup;}for(size_t j=0;j<n[i];j++)if(((unsigned char*)p[i])[j]){err=2;goto cleanup;}}
        else{n[i]=sz;p[i]=malloc(n[i]);++duke_heap_alignment_receipt[9];if(!sample(p[i],n[i])){err=3;goto cleanup;}}
        for(size_t j=0;j<n[i];j++)((unsigned char*)p[i])[j]=byte_at(i,j);
    }
    peak(p,n,N);
    for(unsigned i=0;i<N;i++){
        const size_t old=n[i],sz=(i%3u)?old*3u+7u:old/2u+1u;
        uintptr_t oldaddr=(uintptr_t)p[i];void*q=realloc(p[i],sz);++duke_heap_alignment_receipt[11];
        if(!q){err=4;goto cleanup;}p[i]=q;n[i]=sz;if((uintptr_t)q!=oldaddr)++duke_heap_alignment_receipt[16];
        if(!sample(q,sz)){err=5;goto cleanup;}const size_t keep=old<sz?old:sz;
        for(size_t j=0;j<keep;j++)if(((unsigned char*)q)[j]!=byte_at(i,j)){err=6;goto cleanup;}
    }
    peak(p,n,N);
    a=aligned_alloc(16,96);++duke_heap_alignment_receipt[12];if(!sample(a,96)||((uintptr_t)a&15u)){err=7;goto cleanup;}
    b=aligned_alloc(64,128);++duke_heap_alignment_receipt[12];if(!sample(b,128)||((uintptr_t)b&63u)){err=8;goto cleanup;}
    for(unsigned i=0;i<V;i++){
        const unsigned count=1+i%4;const size_t sz=count*sizeof(spheres_t);
        v[i]=(spheres_t*)realloc(nullptr,sz);++duke_heap_alignment_receipt[11];++duke_heap_alignment_receipt[24];
        if(!sample(v[i],sz)){err=9;goto cleanup;}
        if((uintptr_t)v[i]&15u){++duke_heap_alignment_receipt[18];continue;}
        memset(v[i],0,sz);
        for(unsigned j=0;j<count;j++)for(int k=0;k<4;k++){
            v[i][j].z[k]=(float)(i*16+j*4+(unsigned)k);++duke_heap_alignment_receipt[17];
        }
        for(unsigned j=0;j<count;j++)for(int k=0;k<4;k++)if(v[i][j].z[k]!=(float)(i*16+j*4+(unsigned)k)||v[i][j].x[k]!=0.0f||v[i][j].y[k]!=0.0f||v[i][j].radius[k]!=0.0f){err=10;goto cleanup;}
    }
    if(EXPECT_16&&(duke_heap_alignment_receipt[15]!=0||duke_heap_alignment_receipt[18]!=0||duke_heap_alignment_receipt[17]!=160)){err=11;goto cleanup;}
cleanup:
    for(unsigned i=0;i<V;i++)release(v[i]);release(b);release(a);for(unsigned i=0;i<N;i++)release(p[i]);free(nullptr);
    return err;
}
int main(){duke_heap_alignment_receipt[7]=(uint32_t)check();__atomic_store_n(&duke_heap_alignment_receipt[6],1u,__ATOMIC_RELEASE);while(1)Sleep(1000);}
