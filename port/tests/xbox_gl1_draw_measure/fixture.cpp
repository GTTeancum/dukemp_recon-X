#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#if defined(DUKEMP_XBOX)
#include <windows.h>
#else
struct LARGE_INTEGER { long long QuadPart; };
static uint64_t fake_ticks=1000;
static unsigned counter_calls,frequency_calls;
static bool QueryPerformanceFrequency(LARGE_INTEGER *f){++frequency_calls;f->QuadPart=1000000;return true;}
static bool QueryPerformanceCounter(LARGE_INTEGER *q){++counter_calls;q->QuadPart=(long long)fake_ticks;return true;}
static unsigned GetCurrentThreadId(){return 28;}
#endif
#include "xbox_gl1_draw_measure.inc"

struct draw_fixture_receipt_t {
    uint32_t magic[4],version,size,sequence,status,hold,checks,calls,
        arrays,indexed,sample_arrays,sample_indexed,clock_count,publications;
};
static_assert(sizeof(draw_fixture_receipt_t)==68,"draw fixture ABI");
extern "C" {alignas(16) volatile draw_fixture_receipt_t duke_gl1_draw_fixture_receipt={
    {0x454b5544,0x4d575244,0x31545354,0x54504352},1,sizeof(draw_fixture_receipt_t)
};}
static unsigned checks,calls,publishes;
static volatile unsigned model_scalar;
static void finish_fixture(unsigned ok,unsigned hold){
    duke_gl1_draw_fixture_receipt.sequence=1;duke_gl1_draw_fixture_receipt.status=ok?1:2;
    duke_gl1_draw_fixture_receipt.hold=hold;duke_gl1_draw_fixture_receipt.checks=checks;
    duke_gl1_draw_fixture_receipt.calls=calls;
    __atomic_store_n(&duke_gl1_draw_fixture_receipt.sequence,2u,__ATOMIC_RELEASE);
}
static void ck(bool yes){++checks;if(!yes){
    finish_fixture(0,checks);
#if defined(DUKEMP_XBOX)
    for(;;)Sleep(1000);
#else
    fprintf(stderr,"HOLD %u\n",checks);abort();
#endif
}}
struct independent_count {
    unsigned calls,samples;
    uint64_t bytes,vertices,submitted,sbytes,svertices,ssubmitted;
    uint64_t ticks[5],max[5],total,max_total;
};
static independent_count want[2];
static uint64_t read64(const volatile gl1_draw_u64 &v){return ((uint64_t)v.hi<<32)|v.lo;}
static void model_phase(unsigned n){
#if defined(DUKEMP_XBOX)
    for(unsigned i=0;i<16;++i)model_scalar+=n+i;
#else
    fake_ticks+=n;
    model_scalar+=n;
#endif
}
static void check_receipt(){
    const volatile auto &r=duke_xbox_gl1_draw_measure_receipt;
    ck(r.size==376&&r.sequence==2u*publishes&&r.status==1&&!r.invalid);
    ck(r.owner_thread==(uint32_t)GetCurrentThreadId()&&r.sample_period==16&&r.publish_period==64&&read64(r.frequency)>0);
#if !defined(DUKEMP_XBOX)
    ck(read64(r.frequency)==1000000);
#endif
    for(unsigned k=0;k<2;++k){
        const volatile gl1_draw_bucket &b=r.kind[k];const independent_count &w=want[k];
        ck(b.attempts==w.calls&&b.completed==w.calls&&b.sampled==w.samples&&b.valid==w.samples);
        ck(read64(b.stage_bytes)==w.bytes&&read64(b.stage_vertices)==w.vertices&&read64(b.submitted)==w.submitted);
        ck(read64(b.sample_bytes)==w.sbytes&&read64(b.sample_vertices)==w.svertices&&read64(b.sample_submitted)==w.ssubmitted);
        uint64_t sum=0;
        for(unsigned i=0;i<5;++i){
            const uint64_t t=read64(b.ticks[i]),m=read64(b.maximum[i]);
            ck(m<=t&&m<=read64(b.max_total));
#if !defined(DUKEMP_XBOX)
            ck(t==w.ticks[i]&&m==w.max[i]);
#endif
            sum+=t;
        }
        ck(read64(b.total)==sum&&read64(b.max_total)<=sum);
#if !defined(DUKEMP_XBOX)
        ck(sum==w.total&&read64(b.max_total)==w.max_total);
#endif
    }
}
int main(){
    ck(!duke_xbox_gl1_draw_measure_receipt.sequence&&duke_xbox_gl1_draw_measure_receipt.size==376);
    for(unsigned d=0;d<256;++d){
        unsigned k=d%5u<2u?0u:1u,n=10u+d%53u,v=k?n/2u+1u:n,bytes=(v*24u+15u)&~15u;
        independent_count &w=want[k];const bool sample=(w.calls%16u)==0;
        ++w.calls;w.bytes+=bytes;w.vertices+=v;w.submitted+=n;
        if(sample){++w.samples;w.sbytes+=bytes;w.svertices+=v;w.ssubmitted+=n;}
        const unsigned before=duke_xbox_gl1_draw_measure_receipt.sequence;
        unsigned phase[5];uint64_t total=0;
        for(unsigned j=0;j<5;++j){phase[j]=(j+1u)*(1u+d%31u)+3u*k;total+=phase[j];}
        if(sample){
            w.total+=total;if(total>w.max_total)w.max_total=total;
            for(unsigned j=0;j<5;++j){w.ticks[j]+=phase[j];if(phase[j]>w.max[j])w.max[j]=phase[j];}
        }
        // Synthetic timer hooks only, not GL calls, video or real draw output.
        gdm_begin(k,n);model_phase(phase[0]);gdm_shape(v,bytes);
        model_phase(phase[1]);gdm_point(2);model_phase(phase[2]);gdm_point(3);
        model_phase(phase[3]);gdm_point(4);model_phase(phase[4]);gdm_point(5);gdm_finish();
        ++calls;
        if(calls==1||calls%64u==0){++publishes;check_receipt();}else ck(duke_xbox_gl1_draw_measure_receipt.sequence==before);
#if !defined(DUKEMP_XBOX)
        ck(frequency_calls==1&&counter_calls==6u*(want[0].samples+want[1].samples));
#endif
    }
    ck(calls==256&&publishes==5&&want[0].calls==103&&want[1].calls==153&&want[0].samples==7&&want[1].samples==10);
    ck(read64(duke_xbox_gl1_draw_measure_receipt.kind[0].total)+read64(duke_xbox_gl1_draw_measure_receipt.kind[1].total)>0&&model_scalar>0);
    duke_gl1_draw_fixture_receipt.arrays=want[0].calls;duke_gl1_draw_fixture_receipt.indexed=want[1].calls;
    duke_gl1_draw_fixture_receipt.sample_arrays=want[0].samples;duke_gl1_draw_fixture_receipt.sample_indexed=want[1].samples;
    duke_gl1_draw_fixture_receipt.clock_count=6u*(want[0].samples+want[1].samples);duke_gl1_draw_fixture_receipt.publications=publishes;
    finish_fixture(1,0);
#if defined(DUKEMP_XBOX)
    for(;;)Sleep(1000);
#else
    printf("PASS %u checks, %u hook cycles, %u real host-stub queries, %u publications\n",checks,calls,counter_calls,publishes);
#endif
}
