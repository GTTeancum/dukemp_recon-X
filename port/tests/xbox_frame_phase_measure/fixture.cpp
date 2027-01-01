#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#if defined(DUKEMP_XBOX)
#include <windows.h>
#else
struct LARGE_INTEGER {long long QuadPart;};
static uint64_t fake_ticks=1000;
static unsigned queries,freq_queries;
static bool QueryPerformanceFrequency(LARGE_INTEGER *f){++freq_queries;f->QuadPart=1000000;return true;}
static bool QueryPerformanceCounter(LARGE_INTEGER *q){++queries;q->QuadPart=(long long)fake_ticks;return true;}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
#endif
#include "xbox_frame_phase_measure.inc"

struct phase_fixture_receipt_t{
 uint32_t magic[4],version,size,sequence,status,hold,checks,normal,quit,samples,expected_queries,publications;
};
static_assert(sizeof(phase_fixture_receipt_t)==60,"fixture receipt ABI");
extern "C" {alignas(16) volatile phase_fixture_receipt_t duke_frame_phase_fixture_receipt={
 {0x454b5544,0x53414850,0x31545354,0x54504352},1,sizeof(phase_fixture_receipt_t)
};}
static unsigned checks,normal,quits,samples,expect_queries,publishes;
static volatile unsigned scalar_work;
static void finish(unsigned pass,unsigned hold){
 auto&r=duke_frame_phase_fixture_receipt;r.sequence=1;r.status=pass?1:2;r.hold=hold;r.checks=checks;
 r.normal=normal;r.quit=quits;r.samples=samples;r.expected_queries=expect_queries;r.publications=publishes;
 __atomic_store_n(&r.sequence,2u,__ATOMIC_RELEASE);
}
static void ck(bool yes){++checks;if(!yes){finish(0,checks);
#if defined(DUKEMP_XBOX)
 for(;;)Sleep(1000);
#else
 fprintf(stderr,"HOLD %u\n",checks);abort();
#endif
}}
static void work(unsigned duration){
#if defined(DUKEMP_XBOX)
 for(unsigned i=0;i<32;++i)scalar_work+=duration+i;
#else
 fake_ticks+=duration;scalar_work+=duration;
#endif
}
struct expected_bin{unsigned count,samples;uint64_t total,maximum;};
static expected_bin expected_values[19];
static uint64_t full_ticks,full_max,residual_ticks,residual_max,frame_total,frame_residual;
static uint64_t read64(const volatile frame_phase_u64 &v){return ((uint64_t)v.hi<<32)|v.lo;}
static void phase(unsigned k,unsigned time,bool sample){
 fpm_enter(k);work(time);fpm_leave(k);
 expected_bin &b=expected_values[k];++b.count;
 frame_total+=time;
 if(sample){++b.samples;b.total+=time;if(time>b.maximum)b.maximum=time;expect_queries+=2;}
}
static void gap(unsigned time){work(time);frame_total+=time;frame_residual+=time;}
static void check_receipt(){
 const volatile auto&r=duke_xbox_frame_phase_receipt;
 ck(r.size==568&&r.sequence==2u*publishes&&r.status==1&&!r.invalid);
 ck(r.owner_thread==(uint32_t)GetCurrentThreadId()&&r.sample_period==16&&r.publish_period==64&&r.phases==19&&read64(r.frequency)>0);
 ck(r.attempts==normal+quits&&r.normal==normal&&r.quit==quits&&r.sampled==samples&&r.valid==samples);
#if !defined(DUKEMP_XBOX)
 ck(read64(r.frequency)==1000000&&read64(r.frame_ticks)==full_ticks&&read64(r.frame_max)==full_max);
 ck(read64(r.residual_ticks)==residual_ticks&&read64(r.residual_max)==residual_max);
#endif
 uint64_t sum=read64(r.residual_ticks);
 for(unsigned k=0;k<19;++k){
  const volatile frame_phase_bin &b=r.phase[k];const expected_bin &e=expected_values[k];
  ck(b.completed==e.count&&b.sampled==e.samples);
  uint64_t t=read64(b.ticks),m=read64(b.maximum);ck(m<=t&&m<=read64(r.frame_max));sum+=t;
#if !defined(DUKEMP_XBOX)
  ck(t==e.total&&m==e.maximum);
#endif
 }
 ck(sum==read64(r.frame_ticks)&&read64(r.frame_max)<=sum&&read64(r.residual_max)<=read64(r.frame_max));
}
int main(){
 ck(!duke_xbox_frame_phase_receipt.sequence&&duke_xbox_frame_phase_receipt.size==568);
 const unsigned pri[10]={0u,1u,10u,98u,~0u-2u,~0u-1u,~0u,42u,0u,~0u-1u};
 const unsigned id[10]={0,0,0,0,0,1,0,0,1,0};
 const unsigned kind[10]={0,1,2,3,4,5,6,7,7,7};
 for(unsigned k=0;k<10;++k)ck(fpm_group(pri[k],id[k])==kind[k]);
 for(unsigned frame=0;frame<192;++frame){
  const bool sample=frame%16u==0;
  const unsigned before=duke_xbox_frame_phase_receipt.sequence;
  frame_total=frame_residual=0;fpm_begin();if(sample){++samples;expect_queries+=2;}
  gap(3u+frame%5u);phase(0,7u+frame%11u,sample);
  for(unsigned k=0;k<10;++k){
   const unsigned g=fpm_group(pri[k],id[k]);ck(g==kind[k]);
   gap(1u);
   // Real observer numeric call boundaries; modeled ordinary positive callbacks.
   // Some entries are inactive, but their actual system callback still returns.
   if((frame+k)%4u!=0)phase(1u+g,5u+((frame+k)%17u),sample);
   gap(2u);phase(9u+g,3u+((frame+2u*k)%13u),sample);
  }
  gap(2u);phase(17,15u+frame%9u,sample);gap(2u);phase(18,8u+frame%7u,sample);
  const bool quit=frame==191;gap(1u);fpm_finish(quit);if(quit)++quits;else ++normal;
  if(sample){
   full_ticks+=frame_total;if(frame_total>full_max)full_max=frame_total;
   residual_ticks+=frame_residual;if(frame_residual>residual_max)residual_max=frame_residual;
  }
  if(frame==0||(frame+1)%64u==0){++publishes;check_receipt();}else ck(duke_xbox_frame_phase_receipt.sequence==before);
#if !defined(DUKEMP_XBOX)
  ck(queries==expect_queries&&freq_queries==1);
#endif
 }
 ck(normal==191&&quits==1&&samples==12&&publishes==4);
 ck(read64(duke_xbox_frame_phase_receipt.frame_ticks)>0&&scalar_work>0);
 finish(1,0);
#if defined(DUKEMP_XBOX)
 for(;;)Sleep(1000);
#else
 printf("PASS %u checks, %u regular/%u quit, %u samples, %u QPC calls, %u publications\n",checks,normal,quits,samples,queries,publishes);
#endif
}
