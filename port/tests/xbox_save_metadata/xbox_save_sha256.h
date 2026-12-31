#ifndef PORT_SAVE_SHA256_H
#define PORT_SAVE_SHA256_H
#include <stdint.h>
#include <stddef.h>

struct port_save_sha256 {
    uint32_t h[8];
    uint64_t count;
    unsigned used;
    unsigned char block[64];
};
static inline uint32_t port_sha_rotr(uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}
static inline void port_sha_block(port_save_sha256& s,const unsigned char *b)
{
    static constexpr uint32_t k[64]={
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
    };
    uint32_t w[64];
    for(unsigned i=0;i<16;++i)w[i]=((uint32_t)b[4*i]<<24)|((uint32_t)b[4*i+1]<<16)|((uint32_t)b[4*i+2]<<8)|b[4*i+3];
    for(unsigned i=16;i<64;++i){
        const uint32_t a=w[i-15],z=w[i-2];
        w[i]=w[i-16]+(port_sha_rotr(a,7)^port_sha_rotr(a,18)^(a>>3))+w[i-7]+(port_sha_rotr(z,17)^port_sha_rotr(z,19)^(z>>10));
    }
    uint32_t a=s.h[0],c=s.h[2],b0=s.h[1],d=s.h[3],e=s.h[4],f=s.h[5],g=s.h[6],h=s.h[7];
    for(unsigned i=0;i<64;++i){
        const uint32_t t1=h+(port_sha_rotr(e,6)^port_sha_rotr(e,11)^port_sha_rotr(e,25))+((e&f)^(~e&g))+k[i]+w[i];
        const uint32_t t2=(port_sha_rotr(a,2)^port_sha_rotr(a,13)^port_sha_rotr(a,22))+((a&b0)^(a&c)^(b0&c));
        h=g;g=f;f=e;e=d+t1;d=c;c=b0;b0=a;a=t1+t2;
    }
    s.h[0]+=a;s.h[1]+=b0;s.h[2]+=c;s.h[3]+=d;s.h[4]+=e;s.h[5]+=f;s.h[6]+=g;s.h[7]+=h;
}
static inline void port_sha_init(port_save_sha256& s)
{
    s={};s.h[0]=0x6a09e667u;s.h[1]=0xbb67ae85u;s.h[2]=0x3c6ef372u;s.h[3]=0xa54ff53au;
    s.h[4]=0x510e527fu;s.h[5]=0x9b05688cu;s.h[6]=0x1f83d9abu;s.h[7]=0x5be0cd19u;
}
static inline bool port_sha_valid(const port_save_sha256& s)
{
    return s.count<=UINT64_MAX/8&&s.used<64&&s.used==(unsigned)(s.count&63);
}
static inline bool port_sha_update(port_save_sha256& s,const void *p,size_t n)
{
    if(!port_sha_valid(s)||(!p&&n)||n>UINT64_MAX/8-s.count)return false;
    const unsigned char *q=(const unsigned char*)p;
    s.count+=n;
    while(n){
        const size_t take=n<64-s.used?n:64-s.used;
        for(size_t i=0;i<take;++i)s.block[s.used+i]=q[i];
        s.used+=(unsigned)take;q+=take;n-=take;
        if(s.used==64){port_sha_block(s,s.block);s.used=0;}
    }
    return true;
}
static inline bool port_sha_final(const port_save_sha256& in,unsigned char *out)
{
    if(!out||!port_sha_valid(in))return false;
    port_save_sha256 s=in;const uint64_t bits=s.count*8;
    s.block[s.used++]=0x80;
    if(s.used>56){while(s.used<64)s.block[s.used++]=0;port_sha_block(s,s.block);s.used=0;}
    while(s.used<56)s.block[s.used++]=0;
    for(unsigned i=0;i<8;++i)s.block[56+i]=(unsigned char)(bits>>(56-8*i));
    port_sha_block(s,s.block);
    for(unsigned i=0;i<8;++i)for(unsigned j=0;j<4;++j)out[4*i+j]=(unsigned char)(s.h[i]>>(24-8*j));
    return true;
}
#endif
