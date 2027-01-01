// Sparse numeric timing of existing process-frame calls; no state or names emitted.
#include <stdint.h>
extern "C" unsigned long GetCurrentThreadId(void);
struct frame_phase_u64 {uint32_t lo,hi;};
struct frame_phase_bin {uint32_t completed,sampled;frame_phase_u64 ticks,maximum;};
struct frame_phase_receipt_t {
    uint32_t magic[4],version,size,sequence,status,invalid,owner_thread,sample_period,publish_period,
        attempts,normal,quit,sampled,valid,phases;
    frame_phase_u64 frequency,frame_ticks,frame_max,residual_ticks,residual_max;
    frame_phase_bin phase[19];
};
static_assert(sizeof(frame_phase_receipt_t)==568,"frame phase receipt ABI");
extern "C" {__attribute__((aligned(16))) volatile frame_phase_receipt_t duke_xbox_frame_phase_receipt={
    {0x454b5544,0x53414850,0x314c4758,0x54504352},1,sizeof(frame_phase_receipt_t)
};}
static frame_phase_receipt_t fpm;
static uint32_t fpm_seq,fpm_thread;
struct frame_phase_call {
    bool active,sample;
    unsigned phase;
    uint64_t start,phase_start,last_end,sum;
};
static frame_phase_call fpm_call;
static const unsigned fpm_period=16,fpm_publish_period=64,fpm_none=19;
static uint64_t fpm_value(const frame_phase_u64 &v){return ((uint64_t)v.hi<<32)|v.lo;}
static void fpm_put(frame_phase_u64 &v,uint64_t n){v.lo=(uint32_t)n;v.hi=(uint32_t)(n>>32);}
static void fpm_bad(unsigned why){__atomic_fetch_or(&duke_xbox_frame_phase_receipt.invalid,why,__ATOMIC_RELEASE);}
static bool fpm_ok(){return !__atomic_load_n(&duke_xbox_frame_phase_receipt.invalid,__ATOMIC_ACQUIRE);}
static void fpm_inc(uint32_t &v){if(v==~(uint32_t)0)fpm_bad(1);else ++v;}
static void fpm_add(frame_phase_u64 &v,uint64_t n){
    const uint64_t old=fpm_value(v);
    if(n>~(uint64_t)0-old)fpm_bad(1);else fpm_put(v,old+n);
}
static void fpm_max(frame_phase_u64 &v,uint64_t n){if(n>fpm_value(v))fpm_put(v,n);}
static bool fpm_thread_ok(){
    if(!fpm_ok())return false;
    const uint32_t tid=(uint32_t)GetCurrentThreadId();
    uint32_t owner=__atomic_load_n(&fpm_thread,__ATOMIC_ACQUIRE);
    if(!tid){fpm_bad(2);return false;}
    if(!owner){
        __atomic_compare_exchange_n(&fpm_thread,&owner,tid,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
        owner=__atomic_load_n(&fpm_thread,__ATOMIC_ACQUIRE);
    }
    if(owner!=tid){fpm_bad(2);return false;}
    return fpm_ok();
}
static bool fpm_now(uint64_t &out){
    LARGE_INTEGER q={};
    if(!QueryPerformanceCounter(&q)||q.QuadPart<0){fpm_bad(4);return false;}
    out=(uint64_t)q.QuadPart;return true;
}
// Only the original registration priorities and entry ID; never process names or pointers.
// 0 input/begin, 1 spawn, 2 server, 3 game, 4 UI, 5 end/present, 6 system, 7 other.
static unsigned fpm_group(unsigned priority,unsigned id){
    if(id==0){
        switch(priority){
        case 0u:return 0;case 1u:return 1;case 10u:return 2;case 98u:return 3;
        case ~0u-2u:return 4;case ~0u:return 6;
        }
    }
    if(id==1u&&priority==~0u-1u)return 5;
    return 7;
}
static void fpm_publish(){
    const uint64_t done=(uint64_t)fpm.normal+fpm.quit;
    const uint64_t want=done?1u+(done-1u)/fpm_period:0u;
    uint64_t sum=fpm_value(fpm.residual_ticks);
    for(unsigned i=0;i<19;++i){
        const frame_phase_bin &b=fpm.phase[i];const uint64_t n=fpm_value(b.ticks);
        if(n>~(uint64_t)0-sum)fpm_bad(1);else sum+=n;
        if(b.sampled>b.completed||fpm_value(b.maximum)>n||
           fpm_value(b.maximum)>fpm_value(fpm.frame_max))fpm_bad(8);
    }
    if(done!=fpm.attempts||want!=fpm.sampled||want!=fpm.valid||
       sum!=fpm_value(fpm.frame_ticks)||fpm_value(fpm.residual_max)>fpm_value(fpm.frame_max)||
       (uint64_t)fpm.phase[0].completed!=done||(uint64_t)fpm.phase[17].completed!=done||
       (uint64_t)fpm.phase[18].completed!=done||fpm.phase[0].sampled!=want||
       fpm.phase[17].sampled!=want||fpm.phase[18].sampled!=want)fpm_bad(8);
    fpm.owner_thread=fpm_thread;fpm.sample_period=fpm_period;fpm.publish_period=fpm_publish_period;fpm.phases=19;
    if(fpm_seq>=0xfffffffdu){fpm_bad(1);return;}
    __atomic_store_n(&duke_xbox_frame_phase_receipt.sequence,++fpm_seq,__ATOMIC_SEQ_CST);
    duke_xbox_frame_phase_receipt.status=fpm_ok()?1u:2u;
    const unsigned char *s=(const unsigned char*)&fpm+9u*sizeof(uint32_t);
    volatile unsigned char *d=(volatile unsigned char*)&duke_xbox_frame_phase_receipt+9u*sizeof(uint32_t);
    for(unsigned i=0;i<sizeof(fpm)-9u*sizeof(uint32_t);++i)d[i]=s[i];
    __atomic_store_n(&duke_xbox_frame_phase_receipt.sequence,++fpm_seq,__ATOMIC_RELEASE);
}
static void fpm_begin(){
    if(!fpm_thread_ok())return;
    if(fpm_call.active){fpm_bad(8);return;}
    fpm_inc(fpm.attempts);if(!fpm_ok())return;
    if(!fpm_value(fpm.frequency)){
        LARGE_INTEGER freq={};
        if(!QueryPerformanceFrequency(&freq)||freq.QuadPart<=0){fpm_bad(4);return;}
        fpm_put(fpm.frequency,(uint64_t)freq.QuadPart);
    }
    fpm_call.active=true;fpm_call.phase=fpm_none;fpm_call.sum=0;
    fpm_call.sample=!((fpm.attempts-1u)&(fpm_period-1u));
    if(fpm_call.sample){fpm_inc(fpm.sampled);if(fpm_now(fpm_call.start))fpm_call.last_end=fpm_call.start;}
}
static void fpm_enter(unsigned kind){
    if(!fpm_ok())return;
    if(!fpm_call.active||kind>=fpm_none||fpm_call.phase!=fpm_none){fpm_bad(8);return;}
    fpm_call.phase=kind;
    if(fpm_call.sample&&fpm_now(fpm_call.phase_start)&&fpm_call.phase_start<fpm_call.last_end)fpm_bad(4);
}
static void fpm_leave(unsigned kind){
    if(!fpm_ok())return;
    if(!fpm_call.active||kind>=fpm_none||kind!=fpm_call.phase){fpm_bad(8);return;}
    frame_phase_bin &b=fpm.phase[kind];fpm_inc(b.completed);
    if(fpm_call.sample){
        uint64_t last;
        if(!fpm_now(last)||last<fpm_call.phase_start){fpm_bad(4);return;}
        const uint64_t dt=last-fpm_call.phase_start;
        if(dt>~(uint64_t)0-fpm_call.sum){fpm_bad(1);return;}
        fpm_call.sum+=dt;fpm_call.last_end=last;
        fpm_inc(b.sampled);fpm_add(b.ticks,dt);fpm_max(b.maximum,dt);
    }
    fpm_call.phase=fpm_none;
}
static void fpm_finish(bool quit){
    // Only after all existing callbacks in this returned frame actually returned.
    if(!fpm_ok())return;
    if(!fpm_call.active||fpm_call.phase!=fpm_none){fpm_bad(8);return;}
    if(quit)fpm_inc(fpm.quit);else fpm_inc(fpm.normal);
    if(fpm_call.sample){
        uint64_t last;
        if(!fpm_now(last)||last<fpm_call.last_end||last<fpm_call.start){fpm_bad(4);return;}
        const uint64_t dt=last-fpm_call.start;
        if(dt<fpm_call.sum){fpm_bad(8);return;}
        const uint64_t residual=dt-fpm_call.sum;
        fpm_inc(fpm.valid);fpm_add(fpm.frame_ticks,dt);fpm_max(fpm.frame_max,dt);
        fpm_add(fpm.residual_ticks,residual);fpm_max(fpm.residual_max,residual);
    }
    fpm_call.active=false;
    if(fpm.attempts==1u||!(fpm.attempts&(fpm_publish_period-1u))||!fpm_ok())fpm_publish();
}
