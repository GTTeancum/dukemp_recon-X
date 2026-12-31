#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "xbox_lazy_scratch.h"
// Detached substitutes are only the surrounding renderer plumbing; exactly
// extracted owner/cursor functions below, actual NXDK VM and CRT allocator.
struct cvar_t {const char *name,*value;};
static unsigned registrations,drawn,messages;
static void cvar_register_variable(cvar_t*,bool){++registrations;}
static void port_drawn(){++drawn;}
static void message(const char*,...){++messages;}
struct {void *own,*left,*scene,*flush;} port_batches={};
static void *mem_sys_alloc(unsigned n){return malloc(n);}
static void *mem_sys_realloc(void*p,unsigned n){return realloc(p,n);}
static void mem_sys_free(void*p){free(p);}
extern "C" size_t dlmalloc_usable_size(void*);
unsigned mem_sys_size(void*p){return (unsigned)dlmalloc_usable_size(p);}
#define P3_EXPORT
#include "frame_owner_under_test.inc"
struct Receipt {uint32_t magic[4],version,size,sequence,status,checks,hold,
  before,baseline_live,baseline_close,lazy_reserved,lazy_highwater,lazy_reset,
  promotion_live,final_close,compared,zeroed,negative,drawn_count,
  copies,logical,backing,heap_usable,immediate_survived,registrations_count,
  source_messages,old_pages,new_pages,old_reserved,new_reserved;};
static_assert(sizeof(Receipt)==132,"fixture ABI");
extern "C" {alignas(16) volatile Receipt duke_lazy_frame_fixture={{0x454b5544,0x5146434c,0x314c4758,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt&r=duke_lazy_frame_fixture;
static bool ck(bool ok){++r.checks;if(!ok){r.hold=r.checks;return false;}return true;}
static unsigned avail(){MM_STATISTICS s={};s.Length=sizeof(s);return NT_SUCCESS(MmQueryStatistics(&s))?s.AvailablePages:UINT32_MAX;}
static unsigned char val(unsigned i,unsigned seed){return (unsigned char)(i*13u+(i>>8)+seed);}
static void fill(char*p,unsigned a,unsigned b,unsigned seed){for(unsigned i=a;i<b;++i)p[i]=(char)val(i,seed);}
static bool same(const char*p,unsigned a,unsigned b,unsigned seed){
 for(unsigned i=a;i<b;++i)if((unsigned char)p[i]!=val(i,seed))return ck(false);r.compared+=b-a;return ck(true);
}
static bool zero(const char*p,unsigned a,unsigned b){
 for(unsigned i=a;i<b;++i)if(p[i])return ck(false);r.zeroed+=b-a;return ck(true);
}
static bool state(char*p,unsigned at,DWORD want){MEMORY_BASIC_INFORMATION m={};return ck(VirtualQuery(p+at,&m,sizeof(m))==sizeof(m)&&m.State==want);}
static bool run(){
 constexpr unsigned cap=262144,high=58416,prefix=61440,large=393216;
 char*w=(char*)malloc(32);if(!ck(w!=nullptr))return false;free(w);
 // Direct ordinary reference cost, not an inferred VM query on malloc.
 r.before=avail();char*full=(char*)malloc(cap);if(!ck(full!=nullptr))return false;
 fill(full,0,cap,1);if(!same(full,0,cap,1))return false;r.baseline_live=avail();
 free(full);r.baseline_close=avail();
 auto &f=duke_xbox_lazy_frame_cache_receipt;
 rend_cache_init();char*a=cache_buffer;r.lazy_reserved=avail();
 if(!ck(a&&cache_next==a&&cache_from==a&&!cache_exceeded&&registrations==1)||
    !ck(f.status==1&&f.owner_kind==1&&f.logical==cap&&f.backing==cap&&f.data_committed==0&&f.reserved==cap+4096&&f.heap_usable==0)||
    !state(a,0,MEM_RESERVE))return false;
 char*b=port_xbox_lazy_scratch_reserve(256000);if(!ck(b&&b!=a&&port_xbox_lazy_scratch_prepare(b,0,4096,1)))return false;
 fill(b,0,4096,17);
 if(!ck(rend_cache_alloc(58391)==a&&cache_next==a+58392)||
    !ck(rend_cache_alloc(24)==a+58392&&cache_next==a+high)||
    !ck(f.peak_rounded==high&&f.data_committed==prefix&&f.owner_kind==1)||
    !zero(a,0,prefix)||!state(a,prefix,MEM_RESERVE))return false;
 fill(a,0,high,3);r.lazy_highwater=avail();
 port_xbox_lazy_scratch_info_t q={};
 if(!ck(port_xbox_lazy_scratch_snapshot(a,cap,&q)&&q.capacity==cap&&q.data_committed==prefix&&q.reserved==cap+4096))return false;
 r.old_pages=q.data_committed/4096;r.old_reserved=q.reserved;
 // Every rejected call has a trusted live base; no stale owner access.
 port_xbox_lazy_scratch_info_t bad={7,8,9};unsigned copied=0xdeadbeef;
 char*d=(char*)malloc(large);if(!ck(d!=nullptr))return false;
 fill(d,0,64,9);
 if(!ck(!port_xbox_lazy_scratch_snapshot(a,cap-1,&bad)&&bad.capacity==7&&bad.data_committed==8&&bad.reserved==9)||
    !ck(!port_xbox_lazy_scratch_snapshot(a,cap,(port_xbox_lazy_scratch_info_t*)a))||
    !ck(!port_xbox_lazy_scratch_retire_to(a,cap-1,d,large,&copied))||
    !ck(!port_xbox_lazy_scratch_retire_to(a,cap,d,cap-1,&copied))||
    !ck(!port_xbox_lazy_scratch_retire_to(a,cap,a,large,&copied))||
    !ck(!port_xbox_lazy_scratch_retire_to(a,cap,d,large,(unsigned*)d))||
    !ck(!port_xbox_lazy_scratch_retire_to(a,cap,d,large,nullptr))||
    !ck(copied==0xdeadbeef)||!same(d,0,64,9)||!same(a,0,high,3))return false;
 r.negative=7;free(d);
 cache_reset();if(!ck(cache_buffer==a&&cache_next==a&&cache_from==a&&drawn==0)||
   !ck(rend_cache_alloc(7)==a&&cache_next==a+8)||!same(a,0,high,3)||!same(b,0,4096,17)||
   !ck(f.data_committed==prefix&&f.peak_rounded==high&&f.promotions==0))return false;
 fill(a,0,8,5);r.lazy_reset=avail();
 // Actual original over-capacity rejection triggers original next-reset grow.
 if(!ck(!rend_cache_alloc(cap)&&cache_exceeded&&cache_next==a+8))return false;
 cache_reset();a=cache_buffer;
 if(!ck(a&&cache_next==a&&cache_from==a&&!cache_exceeded&&drawn==1&&messages==1)||
    !ck(f.status==1&&f.owner_kind==2&&f.logical==large&&f.backing==large&&f.data_committed==0&&f.reserved==0&&f.heap_usable>=large&&f.promotions==1&&f.growths==1&&f.copied==prefix)||
    !same(a,0,8,5)||!same(a,8,high,3)||!zero(a,high,prefix)||!same(b,0,4096,17))return false;
 r.promotion_live=avail();r.copies=f.copied;r.logical=f.logical;r.backing=f.backing;r.heap_usable=f.heap_usable;
 r.new_pages=(f.heap_usable+4095)/4096;r.new_reserved=f.reserved;
 if(!ck(rend_cache_alloc((int)large-1)==a&&cache_next==a+large))return false;
 fill(a,0,large,11);
 if(!ck(!rend_cache_alloc(1)&&cache_exceeded))return false;
 cache_reset();a=cache_buffer;
 if(!ck(f.owner_kind==2&&f.logical==589824&&f.backing==589824&&f.growths==2&&f.promotions==1&&drawn==2&&messages==2&&cache_next==a)||
    !same(a,0,large,11)||!same(b,0,4096,17))return false;
 rend_cache_shutdown();if(!ck(f.status==2&&f.owner_kind==0&&f.closes==1&&f.data_committed==0&&f.reserved==0&&f.heap_usable==0)||
   !same(b,0,4096,17))return false;
 r.immediate_survived=1;
 if(!ck(port_xbox_lazy_scratch_release(b)))return false;
 // Direct odd-byte owner: final partial committed page must not be copied
 // beyond the trusted logical capacity, including original heap untouched tail.
 char*c=port_xbox_lazy_scratch_reserve(31);d=(char*)malloc(46);
 if(!ck(c&&d&&port_xbox_lazy_scratch_prepare(c,0,31,1))||!zero(c,0,31))return false;
 fill(c,0,31,19);fill(d,0,46,23);copied=0;
 if(!ck(port_xbox_lazy_scratch_retire_to(c,31,d,46,&copied)&&copied==31)||
   !same(d,0,31,19)||!same(d,31,46,23))return false;
 free(d);
 // Reopen genuine same source, which retains its logical capacity after close.
 rend_cache_init();a=cache_buffer;
 if(!ck(f.owner_kind==1&&f.logical==589824&&f.backing==589824&&f.creates==2&&f.closes==1&&f.data_committed==0&&f.peak_rounded==0&&f.copied==0)||
   !state(a,0,MEM_RESERVE)||!ck(rend_cache_alloc(8)==a)||!zero(a,0,8))return false;
 rend_cache_shutdown();if(!ck(f.status==2&&f.owner_kind==0&&f.creates==2&&f.closes==2&&f.promotions==1))return false;
 r.final_close=avail();r.drawn_count=drawn;r.registrations_count=registrations;r.source_messages=messages;
 return ck(r.before!=UINT32_MAX&&r.baseline_live<r.before&&r.lazy_reserved<r.baseline_close&&r.lazy_highwater<r.lazy_reserved&&r.final_close>=r.baseline_live);
}
int main(){r.status=3;bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
