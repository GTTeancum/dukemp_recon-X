// Detached zero-initialized lazy lifetime regression; no game or test script.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "xbox_lazy_check_storage.h"
extern "C" size_t dlmalloc_footprint(void),dlmalloc_usable_size(void*);
extern "C" int dlmalloc_trim(size_t);
typedef unsigned char buffer_t[65536];
typedef uint32_t state_t[2][8192];
union block_t{unsigned char bytes[2196];double align;};
struct decals_t{unsigned char arrays[2160],file[2196],again[2196];block_t m,old;};
static_assert(sizeof(buffer_t)==65536&&sizeof(state_t)==65536&&sizeof(decals_t)==10952,"actual storage shapes");
struct sample_t{uint32_t pages,footprint;};
struct receipt_t{
 uint32_t magic[4],version,size,sequence,status,checks,hold,lazy;
 uint32_t alloc_calls,successful,failed,free_calls,bytes_requested,bytes_usable,zero_bytes,retained_bytes,
    sizes[3],identity_checks;
 sample_t before,acquired,retained,closed,trimmed;
};
static_assert(sizeof(receipt_t)==132,"lazy check fixture ABI");
extern "C" {alignas(16) volatile receipt_t duke_check_lazy_fixture={
 {0x454b5544,0x4253434c,0x314c4758,0x54504352},1,sizeof(receipt_t)
};}
static volatile receipt_t&r=duke_check_lazy_fixture;
static void finish(){r.status=r.hold?2:1;__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
static void req(bool ok){++r.checks;if(!ok){r.hold=r.checks;finish();}}
static bool fail_now;
static void *alloc(size_t n,size_t z){
 ++r.alloc_calls;req(n==1&&z<=65536u);
 if(fail_now){++r.failed;return 0;}
 void*p=calloc(n,z);req(p!=0&&((uintptr_t)p&15u)==0);
 req(r.successful<3);r.sizes[r.successful]=(uint32_t)z;++r.successful;
 r.bytes_requested+=(uint32_t)z;size_t actual=dlmalloc_usable_size(p);req(actual>=z);
 r.bytes_usable+=(uint32_t)actual;return p;
}
static void sample(volatile sample_t&s){MM_STATISTICS m={};m.Length=sizeof(m);req(NT_SUCCESS(MmQueryStatistics(&m)));s.pages=m.AvailablePages;s.footprint=(uint32_t)dlmalloc_footprint();}
#if defined(DUKEMP_CHECK_LAZY_CANDIDATE)
static buffer_t *buf_owner;
static state_t *state_owner;
static decals_t *decals_owner;
#else
static buffer_t static_buffer;
static state_t static_state;
static decals_t static_decals;
#endif
static unsigned char pattern(unsigned i,unsigned seed){return (unsigned char)(i*29+seed*7+(i>>7));}
static void initialize(void*p,unsigned size,unsigned seed){
 unsigned char*b=(unsigned char*)p;
 for(unsigned i=0;i<size;++i){req(!b[i]);++r.zero_bytes;b[i]=pattern(i,seed);}
}
static void verify(const void*p,unsigned size,unsigned seed){const unsigned char*b=(const unsigned char*)p;for(unsigned i=0;i<size;++i){req(b[i]==pattern(i,seed));++r.retained_bytes;}}
int main(){
#if defined(DUKEMP_CHECK_LAZY_CANDIDATE)
 r.lazy=1;
#endif
 sample(r.before);
 buffer_t *negative=0;
 req(!port_xbox_lazy_check_storage(negative,0)&&!negative&&!r.alloc_calls);
 fail_now=true;req(!port_xbox_lazy_check_storage(negative,alloc)&&!negative&&r.failed==1);fail_now=false;
#if defined(DUKEMP_CHECK_LAZY_CANDIDATE)
 req(!buf_owner&&!state_owner&&!decals_owner);
 buffer_t*b=port_xbox_lazy_check_storage(buf_owner,alloc);
 state_t*s=port_xbox_lazy_check_storage(state_owner,alloc);
 decals_t*d=port_xbox_lazy_check_storage(decals_owner,alloc);
 req(b&&s&&d&&r.successful==3&&r.bytes_requested==142024);
#else
 buffer_t*b=&static_buffer;state_t*s=&static_state;decals_t*d=&static_decals;
 req(!r.successful&&!r.bytes_requested);
#endif
 sample(r.acquired);
 initialize(b,sizeof(*b),3);initialize(s,sizeof(*s),5);initialize(d,sizeof(*d),7);
#if defined(DUKEMP_CHECK_LAZY_CANDIDATE)
 req(port_xbox_lazy_check_storage(buf_owner,0)==b);++r.identity_checks;
 req(port_xbox_lazy_check_storage(state_owner,alloc)==s);++r.identity_checks;
 req(port_xbox_lazy_check_storage(decals_owner,alloc)==d);++r.identity_checks;
 req(r.successful==3&&r.alloc_calls==4);
#else
 req(b==&static_buffer&&s==&static_state&&d==&static_decals);r.identity_checks=3;
#endif
 verify(b,sizeof(*b),3);verify(s,sizeof(*s),5);verify(d,sizeof(*d),7);sample(r.retained);
 req(r.zero_bytes==142024&&r.retained_bytes==142024&&r.identity_checks==3&&r.failed==1);
#if defined(DUKEMP_CHECK_LAZY_CANDIDATE)
 // Detached fixture alone releases its private synthetic owners.
 free(b);++r.free_calls;free(s);++r.free_calls;free(d);++r.free_calls;
 req(r.free_calls==r.successful);
#endif
 sample(r.closed);(void)dlmalloc_trim(0);sample(r.trimmed);
 finish();
}
