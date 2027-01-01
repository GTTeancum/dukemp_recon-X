// Sparse timing of existing source renderer bucket phases, no GL/state/geometry change.
#include <stdint.h>
#include <windows.h>
extern "C" unsigned long GetCurrentThreadId(void);
struct rbm_u64 {uint32_t lo,hi;};
struct rbm_bin {uint32_t calls;rbm_u64 ticks,maximum;};
struct rbm_receipt_t {
 uint32_t magic[4],version,size,sequence,status,invalid,thread,period,publish_period,
  attempts,completed,sampled,valid,nested,nested_completed,nested_sampled,phases;
 rbm_u64 frequency,total,maximum,residual,residual_max;
 rbm_bin phase[8];
};
static_assert(sizeof(rbm_receipt_t)==280,"render bucket phase receipt");
extern "C" {__attribute__((aligned(16))) volatile rbm_receipt_t duke_xbox_render_bucket_receipt={
 {0x454b5544,0x544b4252,0x314c4758,0x54504352},1,sizeof(rbm_receipt_t)
};}
namespace {
static rbm_receipt_t rbm;
static unsigned rbm_seq,rbm_thread,rbm_depth;
static bool rbm_sample_active;
static const unsigned rbm_period=64,rbm_publish_period=256,rbm_none=8;
static uint64_t rbm_value(const rbm_u64 &v){return ((uint64_t)v.hi<<32)|v.lo;}
static void rbm_put(rbm_u64 &v,uint64_t n){v.lo=(uint32_t)n;v.hi=(uint32_t)(n>>32);}
static void rbm_bad(unsigned why){__atomic_fetch_or(&duke_xbox_render_bucket_receipt.invalid,why,__ATOMIC_RELEASE);}
static bool rbm_ok(){return !__atomic_load_n(&duke_xbox_render_bucket_receipt.invalid,__ATOMIC_ACQUIRE);}
static void rbm_inc(uint32_t &v){if(v==~(uint32_t)0)rbm_bad(1);else ++v;}
static void rbm_add(rbm_u64 &v,uint64_t n){
 const uint64_t old=rbm_value(v);if(n>~(uint64_t)0-old)rbm_bad(1);else rbm_put(v,old+n);
}
static void rbm_max(rbm_u64 &v,uint64_t n){if(n>rbm_value(v))rbm_put(v,n);}
static bool rbm_thread_ok(){
 if(!rbm_ok())return false;
 const uint32_t tid=(uint32_t)GetCurrentThreadId();uint32_t owner=__atomic_load_n(&rbm_thread,__ATOMIC_ACQUIRE);
 if(!tid){rbm_bad(2);return false;}
 if(!owner){__atomic_compare_exchange_n(&rbm_thread,&owner,tid,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);owner=__atomic_load_n(&rbm_thread,__ATOMIC_ACQUIRE);}
 if(owner!=tid){rbm_bad(2);return false;}return rbm_ok();
}
static bool rbm_now(uint64_t &out){
 LARGE_INTEGER q={};if(!QueryPerformanceCounter(&q)||q.QuadPart<0){rbm_bad(4);return false;}
 out=(uint64_t)q.QuadPart;return true;
}
static void rbm_publish(){
 const uint32_t want=rbm.completed?1+(rbm.completed-1)/rbm_period:0;
 uint64_t sum=rbm_value(rbm.residual);
 for(unsigned i=0;i<rbm_none;++i){
  const rbm_bin &b=rbm.phase[i];const uint64_t n=rbm_value(b.ticks);
  if(n>~(uint64_t)0-sum)rbm_bad(1);else sum+=n;
  if(rbm_value(b.maximum)>n||rbm_value(b.maximum)>rbm_value(rbm.maximum))rbm_bad(8);
 }
 if(rbm_depth||rbm_sample_active||rbm.attempts!=rbm.completed||rbm.sampled!=want||rbm.valid!=want||
    rbm.nested!=rbm.nested_completed||rbm.nested_sampled>rbm.nested||sum!=rbm_value(rbm.total)||
    rbm_value(rbm.residual_max)>rbm_value(rbm.maximum))rbm_bad(8);
 rbm.thread=rbm_thread;rbm.period=rbm_period;rbm.publish_period=rbm_publish_period;rbm.phases=rbm_none;
 if(rbm_seq>=0xfffffffdu){rbm_bad(1);return;}
 __atomic_store_n(&duke_xbox_render_bucket_receipt.sequence,++rbm_seq,__ATOMIC_SEQ_CST);
 duke_xbox_render_bucket_receipt.status=rbm_ok()?1u:2u;
 const unsigned char *s=(const unsigned char*)&rbm+9u*4u;
 volatile unsigned char *d=(volatile unsigned char*)&duke_xbox_render_bucket_receipt+9u*4u;
 for(unsigned i=0;i<sizeof(rbm)-9u*4u;++i)d[i]=s[i];
 __atomic_store_n(&duke_xbox_render_bucket_receipt.sequence,++rbm_seq,__ATOMIC_RELEASE);
}
// Original nested buckets continue; their times belong only to the enclosing
// sampled phase/residual. No double-counted independent totals.
struct rbm_scope {
 bool active,outer,sample;
 unsigned phase;
 uint64_t start,phase_start,last_end,sum;
 __attribute__((noinline)) rbm_scope():active(false),outer(false),sample(false),phase(rbm_none),start(0),phase_start(0),last_end(0),sum(0){
  if(!rbm_thread_ok())return;
  if(rbm_depth==~(uint32_t)0){rbm_bad(1);return;}
  active=true;outer=rbm_depth++==0;
  if(!outer){rbm_inc(rbm.nested);if(rbm_sample_active)rbm_inc(rbm.nested_sampled);return;}
  rbm_inc(rbm.attempts);if(!rbm_ok())return;
  if(!rbm_value(rbm.frequency)){
   LARGE_INTEGER f={};if(!QueryPerformanceFrequency(&f)||f.QuadPart<=0){rbm_bad(4);return;}
   rbm_put(rbm.frequency,(uint64_t)f.QuadPart);
  }
  sample=!((rbm.attempts-1u)&(rbm_period-1u));rbm_sample_active=sample;
  if(sample){rbm_inc(rbm.sampled);if(rbm_now(start))last_end=start;}
 }
 __attribute__((noinline)) void enter(unsigned k){
  if(!sample||!rbm_ok())return;
  if(k>=rbm_none||phase!=rbm_none){rbm_bad(8);return;}phase=k;
  if(rbm_now(phase_start)&&phase_start<last_end)rbm_bad(4);
 }
 __attribute__((noinline)) void leave(unsigned k){
  if(!sample||!rbm_ok())return;
  if(k>=rbm_none||phase!=k){rbm_bad(8);return;}
  uint64_t last;if(!rbm_now(last)||last<phase_start){rbm_bad(4);return;}
  const uint64_t dt=last-phase_start;if(dt>~(uint64_t)0-sum){rbm_bad(1);return;}
  sum+=dt;last_end=last;phase=rbm_none;
  rbm_bin &b=rbm.phase[k];rbm_inc(b.calls);rbm_add(b.ticks,dt);rbm_max(b.maximum,dt);
 }
 __attribute__((noinline)) ~rbm_scope(){
  if(!active)return;
  if(!rbm_depth){rbm_bad(8);return;}
  --rbm_depth;
  if(!outer){rbm_inc(rbm.nested_completed);return;}
  if(rbm_depth)rbm_bad(8);
  if(sample&&rbm_ok()){
   uint64_t end;if(phase!=rbm_none){rbm_bad(8);}
   else if(!rbm_now(end)||end<last_end||end<start||end-start<sum)rbm_bad(4);
   else {const uint64_t dt=end-start,residual=dt-sum;
    rbm_inc(rbm.valid);rbm_add(rbm.total,dt);rbm_max(rbm.maximum,dt);
    rbm_add(rbm.residual,residual);rbm_max(rbm.residual_max,residual);}
  }
  rbm_sample_active=false;rbm_inc(rbm.completed);
  if(rbm.completed==1||!(rbm.completed&(rbm_publish_period-1u))||!rbm_ok())rbm_publish();
 }
private:
 rbm_scope(const rbm_scope &);rbm_scope &operator=(const rbm_scope &);
};

} // private observer implementation
