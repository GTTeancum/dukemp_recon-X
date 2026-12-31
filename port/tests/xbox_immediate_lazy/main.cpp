#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "xbox_lazy_scratch.h"
struct Owner{uint32_t magic[4],version,size,sequence,status,creates,releases,owners,growths,committed,reserved,max_end,capacity,free_before,free_after;};
extern "C" volatile Owner duke_xbox_lazy_scratch_receipt;
struct Receipt{uint32_t magic[4],version,size,seq,status,checks,hold,before,original,original_after,reserved,first,second,full,after,exact,zeroed,stable,invalid,owners;};
static_assert(sizeof(Receipt)==92,"fixture ABI");
extern "C" {alignas(16) volatile Receipt duke_immediate_fixture={{0x454b5544,0x514d4d49,0x314c4758,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt&r=duke_immediate_fixture;
static bool ck(bool ok){++r.checks;if(!ok){r.hold=r.checks;return false;}return true;}
static unsigned avail(){MM_STATISTICS s={};s.Length=sizeof(s);return NT_SUCCESS(MmQueryStatistics(&s))?s.AvailablePages:UINT32_MAX;}
static unsigned char val(unsigned i,unsigned seed){return (unsigned char)(i*13u+(i>>8)+seed);}
static bool preserve(char*p,unsigned n,unsigned seed){for(unsigned i=0;i<n;++i)if((unsigned char)p[i]!=val(i,seed))return ck(false);r.exact+=n;return ck(true);}
static void fill(char*p,unsigned from,unsigned to,unsigned seed){for(unsigned i=from;i<to;++i)p[i]=(char)val(i,seed);}
static bool fresh(char*p,unsigned a,unsigned b){for(unsigned i=a;i<b;++i)if(p[i])return ck(false);r.zeroed+=b-a;return ck(true);}
static bool state(char*p,unsigned at,DWORD want){MEMORY_BASIC_INFORMATION m={};return ck(VirtualQuery(p+at,&m,sizeof(m))==sizeof(m)&&m.State==want);}
// Identical original cursor update, after the target owner prepares the range.
static char* take(char*p,unsigned&used,unsigned count,unsigned stride){if(!port_xbox_lazy_scratch_prepare(p,used,count,stride))return nullptr;char*q=p+used;used+=count*stride;return q;}
static bool run(){
    constexpr unsigned cap=256000,page=4096;
    // Warm the exact pinned production malloc owner before comparing costs.
    char*w=(char*)malloc(32);if(!ck(w!=nullptr))return false;free(w);
    r.before=avail();char*a=(char*)malloc(cap),*b=(char*)malloc(cap);if(!ck(a&&b))return false;fill(a,0,cap,3);fill(b,0,cap,7);r.original=avail();
    if(!preserve(a,cap,3)||!preserve(b,cap,7))return false;free(a);free(b);r.original_after=avail();
    a=port_xbox_lazy_scratch_reserve(cap);b=port_xbox_lazy_scratch_reserve(cap);r.reserved=avail();
    auto&o=duke_xbox_lazy_scratch_receipt;
    if(!ck(a&&b&&a!=b&&((uintptr_t)a&(page-1))==0&&((uintptr_t)b&(page-1))==0)||!ck(o.owners==2&&o.creates==2&&o.committed==2*page&&o.reserved==2*64*page)||!state(a,0,MEM_RESERVE)||!state(b,0,MEM_RESERVE))return false;r.owners=2;
    unsigned ua=0,ub=0;
    if(!ck(take(a,ua,100,16)==a&&ua==1600)||!fresh(a,0,page)||!state(a,page,MEM_RESERVE))return false;fill(a,0,1600,11);r.first=avail();
    if(!ck(take(a,ua,2000,8)==a+1600&&ua==17600)||!ck(o.committed==7*page)||!preserve(a,1600,11)||!fresh(a,page,5*page)||!state(a,5*page,MEM_RESERVE))return false;fill(a,1600,17600,11);
    if(!ck(take(b,ub,128,32)==b&&ub==4096)||!fresh(b,0,page)||!state(b,page,MEM_RESERVE))return false;fill(b,0,page,17);r.second=avail();
    // Reset the original cursor but retain prior content and address; no extra
    // commitment when reusing an existing region.
    ua=0;if(!ck(take(a,ua,32,4)==a&&ua==128)||!preserve(a,17600,11)||!preserve(b,page,17)||!ck(o.growths==3))return false;r.stable=1;
    unsigned old=ua;if(!ck(!take(a,ua,UINT32_MAX,UINT32_MAX)&&ua==old)||!ck(!port_xbox_lazy_scratch_prepare(a,cap+1,1,1))||!ck(!port_xbox_lazy_scratch_reserve(0))||!ck(o.committed==8*page&&o.owners==2))return false;r.invalid=3;
    ua=17600;if(!ck(take(a,ua,cap-ua,1)==a+17600&&ua==cap)||!preserve(a,17600,11)||!fresh(a,5*page,63*page)||!state(a,62*page,MEM_COMMIT)||!ck(o.committed==66*page))return false;fill(a,17600,cap,11);r.full=avail();
    if(!preserve(a,cap,11)||!preserve(b,page,17)||!ck(port_xbox_lazy_scratch_prepare(a,cap,0,UINT32_MAX))||!ck(!port_xbox_lazy_scratch_prepare(a,cap,1,1)))return false;++r.invalid;
    if(!ck(port_xbox_lazy_scratch_release(a)&&o.owners==1&&o.committed==2*page)||!preserve(b,page,17)||!ck(port_xbox_lazy_scratch_release(b)&&o.owners==0&&o.committed==0&&o.reserved==0&&o.releases==2))return false;r.after=avail();
    return ck(r.original<r.before&&r.reserved+2==r.original_after&&r.first+1==r.reserved&&r.second+5==r.first&&r.full+58==r.second&&r.after==r.original_after);
}
int main(){r.status=3;bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
