#ifndef PORT_SAVE_SHA256_SELFTEST_H
#define PORT_SAVE_SHA256_SELFTEST_H
#include "xbox_save_sha256.h"
static inline bool port_sha_match(const unsigned char *bytes,const char *expected){
    static constexpr char hex[]="0123456789abcdef";
    for(unsigned i=0;i<32;++i)if(hex[bytes[i]>>4]!=expected[2*i]||hex[bytes[i]&15]!=expected[2*i+1])return false;
    return expected[64]==0;
}
static inline bool port_save_sha256_selftest(unsigned& checks)
{
    checks=0;
    const auto ck=[&](bool yes){++checks;return yes;};
    struct Vector{unsigned n;const char *hex;};
    static constexpr Vector v[]={
        {0,"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
        {1,"e7cf46a078fed4fafd0b5e3aff144802b853f8ae459a4f0c14add3314b7cc3a6"},
        {55,"2900465fcb533e05a158fd2b3be0e5e3b03740d83060aa3580e0d98a96bf2384"},
        {56,"31454ff48ef36af2f08fd511bdc37d9d5855ac23e992e5ff5445cb6b7674a674"},
        {63,"5f6401b96532c36de4e65beec0409b69b1d181864c8009b7a04f43e5d56350d1"},
        {64,"94eb5de4943613fd048dc93393ab06877405faa39c11f53e9386083339833e7e"},
        {65,"fc518669b6eb4b4dd91827ecacef86689c725bd5bab888fd3b26dbb196eec954"},
        {127,"0fe729ff19257bd6fec853acc2ea355f6b34b58e6c0f684c3e188fcdfcd9baae"},
        {128,"0aedd4856f8eba0963627336ad5144a9a7dbe12498e6066f0165fc97d8ddee4c"},
        {129,"4f1757ae4bffbae86d775b831765b75af154d52f7deaa46dd378051a2d3ad57f"},
        {4095,"14247e71abeac04b1bb56818238f449fe1339e1d9b347ade9224b12460f39d1c"},
        {4096,"4e441a3533bb2c10cd5649981d395744213e09a336746b5a3458fee4057205ec"},
        {4097,"042a02b55ba342cdd30322331816b6e4bca073f33bdb80149dc74a6f949802f4"}
    };
    const unsigned chunk[]={1,7,64,511,4097};
    unsigned char data[4097],out[32],again[32];
    for(unsigned i=0;i<sizeof(data);++i)data[i]=(unsigned char)(i*37+11);
    port_save_sha256 s;
    for(const auto& c:v)for(unsigned part:chunk){
        port_sha_init(s);
        if(!ck(port_sha_update(s,nullptr,0)))return false;
        for(unsigned i=0;i<c.n;){
            unsigned take=c.n-i<part?c.n-i:part;
            if(!port_sha_update(s,data+i,take))return false;
            i+=take;
        }
        if(!ck(s.count==c.n&&port_sha_valid(s)))return false;
        if(!ck(port_sha_final(s,out)&&port_sha_match(out,c.hex)))return false;
        if(!ck(port_sha_final(s,again)&&port_sha_match(again,c.hex)&&s.count==c.n))return false;
    }
    port_sha_init(s);
    if(!ck(port_sha_update(s,"abc",3)&&port_sha_final(s,out)&&port_sha_match(out,
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")))return false;
    port_sha_init(s);
    for(auto& x:data)x='a';
    for(unsigned n=1000000;n;){unsigned take=n<sizeof(data)?n:sizeof(data);if(!port_sha_update(s,data,take))return false;n-=take;}
    if(!ck(s.count==1000000&&port_sha_final(s,out)&&port_sha_match(out,
        "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0")))return false;
    port_sha_init(s);
    if(!ck(!port_sha_update(s,nullptr,1)&&s.count==0&&s.used==0))return false;
    if(!ck(!port_sha_final(s,nullptr)))return false;
    s.used=64;
    if(!ck(!port_sha_update(s,data,1)&&!port_sha_final(s,out)&&s.count==0))return false;
    s.used=0;s.count=UINT64_MAX/8;s.used=(unsigned)(s.count&63);
    if(!ck(!port_sha_update(s,data,1)&&s.count==UINT64_MAX/8))return false;
    return checks==266;
}
#endif
