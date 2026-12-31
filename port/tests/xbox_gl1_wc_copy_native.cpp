// Detached WC stage-copy true native byte parity/timing. No renderer/game/media.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <pbgl.h>
#include <stdint.h>
#include <string.h>
#include "xbox_gl1_wc_copy.h"
enum{MAXN=262144, G=32, CAP=MAXN+128, NROW=13};
struct row_t{uint32_t n,reps,base_lo,base_hi,fast_lo,fast_hi,bytes_per_arm;};
struct receipt_t{
 uint32_t magic[4],version,size,seq,status,checks,hold,cases,selected,fallback,
          compared_lo,compared_hi,before,allocated,after,requested,actual,rows,freq_lo,freq_hi;
 row_t row[NROW];
};
static_assert(sizeof(receipt_t)==456&&sizeof(row_t)==28,"WC copy receipt ABI");
extern "C" {alignas(16) volatile receipt_t duke_wc_stage_copy={
 {0x454b5544,0x59504357,0x314c4758,0x54504352},1,sizeof(receipt_t)};}
static volatile receipt_t&r=duke_wc_stage_copy;
alignas(16) static unsigned char src[CAP],saved[CAP];
static unsigned char *dst;
static uint64_t compared;
static bool ck(bool ok){if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;}
static void fence(){__asm__ volatile("sfence":::"memory");}
static bool pages(uint32_t &out){
 MM_STATISTICS m={};m.Length=sizeof(m);
 if(!NT_SUCCESS(MmQueryStatistics(&m))||!m.TotalPhysicalPages||m.AvailablePages>m.TotalPhysicalPages)return false;
 out=m.AvailablePages;return true;
}
static void fill(size_t n,unsigned seed){
 for(size_t i=0;i<n;++i)src[i]=(unsigned char)(i*29u+seed+i/7u);
 memcpy(saved,src,n);
}
static void reset(size_t n){memset(dst,0xa7,n);fence();}
static bool verify(size_t span,unsigned so,unsigned d,size_t n){
 for(size_t i=0;i<span;++i){
  const unsigned char expected=i>=G+d&&i<G+d+n?saved[G+so+i-(G+d)]:0xa7;
  if(dst[i]!=expected)return false;++compared;
 }
 return true;
}
static bool immutable(size_t n){
 for(size_t i=0;i<n;++i){if(src[i]!=saved[i])return false;++compared;}return true;
}
static __attribute__((noinline)) bool scalar_copy(void*d,const void*s,size_t n){memcpy(d,s,n);fence();return true;}
static __attribute__((noinline)) bool packed_copy(void*d,const void*s,size_t n){return port_xbox_wc_copy_packed(d,s,n);}
static bool parity(){
 const unsigned lengths[]={0,4,12,31,63,64,65,96,128,257,1024,4096,65536,262144};
 const unsigned offsets[]={0,1,7,15};
 for(unsigned n:lengths)for(unsigned so:offsets)for(unsigned d:offsets){
  const unsigned span=2*G+15+n;fill(span,n+so);reset(span);
  if(!ck(scalar_copy(dst+G+d,src+G+so,n))||!ck(verify(span,so,d,n)))return false;
  reset(span);const bool eligible=n>=64u&&so==0&&d==0;
  const bool used=packed_copy(dst+G+d,src+G+so,n);
  if(!ck(used==eligible))return false;
  if(used)++r.selected;
  else{
   // Verify the exact rejected path made no write before original fallback.
   if(!ck(verify(span,so,d,0))||!ck(scalar_copy(dst+G+d,src+G+so,n)))return false;
   ++r.fallback;
  }
  if(!ck(verify(span,so,d,n))||!ck(immutable(span)))return false;
  ++r.cases;
 }
 return ck(!packed_copy(nullptr,src,64)&&!packed_copy(dst,nullptr,64)&&!packed_copy(src,src,64));
}
static bool timed(unsigned n,volatile row_t&z){
 const unsigned span=2*G+n;fill(span,n);
 unsigned reps=1048576u/n;if(reps>32768u)reps=32768u;if(reps<2u)reps=2u;
 z.n=n;z.reps=reps;z.bytes_per_arm=2u*reps*n;
 uint64_t ticks[2]={};
 const unsigned order[]={0,1,1,0};
 for(unsigned arm:order){
  reset(span);unsigned successes=0;
  const uint64_t before=KeQueryPerformanceCounter();
  for(unsigned j=0;j<reps;++j){
   successes+=arm?packed_copy(dst+G,src+G,n):scalar_copy(dst+G,src+G,n);
   __asm__ volatile("":::"memory");
  }
  const uint64_t after=KeQueryPerformanceCounter();
  if(!ck(after>=before&&after-before<=UINT64_MAX-ticks[arm]&&successes==reps))return false;
  ticks[arm]+=after-before;
  if(!ck(verify(span,0,0,n))||!ck(immutable(span)))return false;
 }
 if(!ck(ticks[0]&&ticks[1]))return false;
 z.base_lo=(uint32_t)ticks[0];z.base_hi=(uint32_t)(ticks[0]>>32);
 z.fast_lo=(uint32_t)ticks[1];z.fast_hi=(uint32_t)(ticks[1]>>32);++r.rows;
 return true;
}
int main(){
 r.status=3;r.requested=CAP;
 const uint64_t f=KeQueryPerformanceFrequency();r.freq_lo=(uint32_t)f;r.freq_hi=(uint32_t)(f>>32);
 uint32_t before=0,allocated=0,after=0;
 bool ok=ck(f!=0)&&ck(pages(before));r.before=before;
 if(ok){dst=(unsigned char*)pbgl_alloc(CAP);ok=ck(dst!=nullptr);}
 if(ok){r.actual=(uint32_t)MmQueryAllocationSize(dst);ok=ck(r.actual==((CAP+4095u)&~4095u)&&!((uintptr_t)dst&15u));}
 if(ok){ok=ck(pages(allocated)&&before>=allocated&&before-allocated==r.actual/4096u);r.allocated=allocated;}
 if(ok)ok=parity();
 const unsigned sizes[NROW]={64,96,128,192,256,384,512,768,1024,4096,16384,65536,262144};
 for(unsigned i=0;ok&&i<NROW;++i)ok=timed(sizes[i],r.row[i]);
 if(dst){fence();pbgl_free(dst);dst=nullptr;const bool clean=pages(after)&&after==before;r.after=after;if(ok)ok=ck(clean);}
 if(ok)ok=ck(r.cases==224&&r.selected==9&&r.fallback==215&&r.rows==NROW);
 r.compared_lo=(uint32_t)compared;r.compared_hi=(uint32_t)(compared>>32);
 r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);
}
