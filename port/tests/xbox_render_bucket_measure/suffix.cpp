
static uint64_t calls[8],worktime[8],checksum;
static unsigned checks;
void ck(bool v){++checks;if(!v){printf("HOLD %u\n",checks);abort();}}
static void work(unsigned k,unsigned n){
 ++calls[k];worktime[k]+=n;tick+=n;
 checksum=checksum*UINT64_C(0x9e3779b185ebca87)+((uint64_t)k<<32)+n;
}
#if defined(DUKEMP_XBOX_RENDER_BUCKET_MEASURE) && DUKEMP_XBOX_RENDER_BUCKET_MEASURE
#define RBM_ENTRY rbm_scope rbm_bucket
#define RBM_BEGIN(k) if(rbm_bucket.sample)rbm_bucket.enter(k)
#define RBM_END(k) if(rbm_bucket.sample)rbm_bucket.leave(k)
#else
#define RBM_ENTRY (void)0
#define RBM_BEGIN(k) (void)0
#define RBM_END(k) (void)0
#endif
static __attribute__((noinline)) void body(unsigned id,bool outer){
 RBM_ENTRY;
 tick+=2;
 RBM_BEGIN(0);work(0,3);RBM_END(0);
 RBM_BEGIN(1);work(1,5);RBM_END(1);
 RBM_BEGIN(2);work(2,4+id%3);RBM_END(2);
 if(!(id%2)){
  RBM_BEGIN(3);work(3,7+id%5);
  if(outer&&!(id%7))body(id+1,false);
  RBM_END(3);
 }
 if(!(id%3)){RBM_BEGIN(4);work(4,2);RBM_END(4);}
 for(unsigned i=0;i<1+id%4;++i){
  RBM_BEGIN(5);work(5,6+i);RBM_END(5);
  RBM_BEGIN(6);work(6,11+i);RBM_END(6);
  ++tick;
 }
 if(!(id%11)){RBM_BEGIN(7);work(7,17);RBM_END(7);}
 tick+=4;
}
struct expected {uint64_t count[8],ticks[8],maximum[8],total,residual;};
static void add(expected &e,unsigned k,unsigned n){++e.count[k];e.ticks[k]+=n;if(e.maximum[k]<n)e.maximum[k]=n;}
static expected plan(unsigned id,bool outer,bool inclusive){
 expected e={};
 const unsigned p=1+id%4;
 add(e,0,3);add(e,1,5);add(e,2,4+id%3);
 uint64_t child=0;
 if(!(id%2)){
  if(outer&&!(id%7)){const expected nested=plan(id+1,false,false);child=nested.total;
   if(!inclusive)for(unsigned k=0;k<8;++k){e.count[k]+=nested.count[k];e.ticks[k]+=nested.ticks[k];if(e.maximum[k]<nested.maximum[k])e.maximum[k]=nested.maximum[k];}
  }
  add(e,3,7+id%5+(inclusive?(unsigned)child:0u));
 }
 if(!(id%3))add(e,4,2);
 for(unsigned i=0;i<p;++i){add(e,5,6+i);add(e,6,11+i);}
 if(!(id%11))add(e,7,17);
 e.residual=6+p+(!inclusive&&child?6+(1+(id+1)%4):0);
 e.total=e.residual;for(unsigned k=0;k<8;++k)e.total+=e.ticks[k];
 return e;
}
static uint64_t max64(uint64_t a,uint64_t b){return a>b?a:b;}
static void validate(){
 expected all={},sample={};uint64_t frame_max=0,residual_max=0,nested=0,nested_sample=0;
 for(unsigned id=0;id<1024;++id){
  body(id,true);const expected a=plan(id,true,false);
  all.total+=a.total;for(unsigned k=0;k<8;++k){all.count[k]+=a.count[k];all.ticks[k]+=a.ticks[k];}
  if(!(id%14))++nested;
  if(!(id%64)){
   const expected s=plan(id,true,true);sample.total+=s.total;sample.residual+=s.residual;
   frame_max=max64(frame_max,s.total);residual_max=max64(residual_max,s.residual);
   for(unsigned k=0;k<8;++k){sample.count[k]+=s.count[k];sample.ticks[k]+=s.ticks[k];sample.maximum[k]=max64(sample.maximum[k],s.maximum[k]);}
   if(!(id%14))++nested_sample;
  }
 }
 ck(tick==all.total);for(unsigned k=0;k<8;++k){ck(calls[k]==all.count[k]);ck(worktime[k]==all.ticks[k]);}
#if defined(DUKEMP_XBOX_RENDER_BUCKET_MEASURE) && DUKEMP_XBOX_RENDER_BUCKET_MEASURE
 const volatile rbm_receipt_t &r=duke_xbox_render_bucket_receipt;
 ck(r.magic[0]==0x454b5544&&r.magic[1]==0x544b4252&&r.magic[2]==0x314c4758&&r.magic[3]==0x54504352);
 ck(r.version==1&&r.size==280&&r.sequence==10&&r.status==1&&!r.invalid);
 ck(r.thread==28&&r.period==64&&r.publish_period==256&&r.phases==8);
 ck(r.attempts==1024&&r.completed==1024&&r.sampled==16&&r.valid==16);
 ck(r.nested==nested&&r.nested_completed==nested&&r.nested_sampled==nested_sample);
 #define R64(v) ((uint64_t)(v).lo+((uint64_t)(v).hi<<32))
 ck(R64(r.frequency)==1000000&&R64(r.total)==sample.total&&R64(r.maximum)==frame_max);
 ck(R64(r.residual)==sample.residual&&R64(r.residual_max)==residual_max);
 uint64_t phase_calls=0;
 for(unsigned k=0;k<8;++k){ck(r.phase[k].calls==sample.count[k]);ck(R64(r.phase[k].ticks)==sample.ticks[k]);ck(R64(r.phase[k].maximum)==sample.maximum[k]);phase_calls+=sample.count[k];}
 ck(qpf_calls==1&&qpc_calls==2*(16+phase_calls)&&thread_calls==1024+nested);
 printf("PASS %u outer1024 nested%llu sample16 nested_sample%llu phase_calls%llu QPC%llu QPF%llu thread%llu total%llu residual%llu hash%016llx\n",checks,(unsigned long long)nested,(unsigned long long)nested_sample,(unsigned long long)phase_calls,(unsigned long long)qpc_calls,(unsigned long long)qpf_calls,(unsigned long long)thread_calls,(unsigned long long)sample.total,(unsigned long long)sample.residual,(unsigned long long)checksum);
#else
 ck(!qpc_calls&&!qpf_calls&&!thread_calls);
 printf("PASS %u outer1024 tick%llu hash%016llx\n",checks,(unsigned long long)tick,(unsigned long long)checksum);
#endif
}
static uint64_t now_ns(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
int main(){
 validate();
 // Detached host instrumentation overhead only; synthetic clock calls, no guest/FPS claim.
 for(unsigned round=0;round<7;++round){
  const uint64_t begin=now_ns();
  for(unsigned i=0;i<262144;++i)body(i,true);
  const uint64_t end=now_ns();
  printf("bench %u %llu ns hash %016llx\n",round,(unsigned long long)(end-begin),(unsigned long long)checksum);
 }
}
