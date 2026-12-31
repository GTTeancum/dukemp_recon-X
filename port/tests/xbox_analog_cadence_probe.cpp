// Detached analog-only cadence/ownership probe. Pure synthetic 750 Hz/500 Hz
// biphasic scalar test signals, no game files/media and no captured PCM.
#include <windows.h>
#include <SDL.h>
#include <hal/video.h>
#include <stdint.h>
#include <string.h>

#ifndef DUKEMP_TEST_AV_PACK
#error select the actual AV pack
#endif
static_assert(DUKEMP_TEST_AV_PACK==AV_PACK_STANDARD||DUKEMP_TEST_AV_PACK==AV_PACK_HDTV,"AV pack");

// Exact shared C struct from prepare_xbox_audio_device_trace.py; no array
// alias over a foreign object or whole-struct concurrent copy.
struct duke_sdl_audio_device_trace_t {
    uint32_t magic[4],version,size;
    uint32_t open_enter,hidden_alloc,sem_created,hal_init_return,buffers_allocated,
        buffer_alloc_failure,buffer_bytes,prequeued,play_return,open_return,
        hal_callback_enter,post_success,post_failure,wait_enter,wait_return,wait_success,wait_failure,
        getbuf,play_device_return,close_enter,close_return,last_post_result,last_wait_result,
        last_next_buffer,buffers_released,sem_destroyed;
};
static_assert(sizeof(duke_sdl_audio_device_trace_t)==128,"driver ABI");
extern "C" volatile duke_sdl_audio_device_trace_t duke_sdl_audio_device_trace;
struct Point {
    uint32_t tick, calls, frames, bad, driver[32];
    uint32_t qlo,qhi;
};
struct Cycle {
    uint32_t phase,hold,device,rate,format,channels,samples,size;
    uint32_t paused,closed,quit,reserved;
    Point before_open,start,latest,paused_at,after_close;
};
struct Receipt {
    uint32_t magic[4],version,size,sequence,status,adapter,encoder,cycle;
    uint32_t freqlo,freqhi;
    Cycle rows[2];
};
static_assert(sizeof(Point)==152,"point ABI");
static_assert(sizeof(Cycle)==808,"cycle ABI");
static_assert(sizeof(Receipt)==1668,"receipt ABI");
extern "C" { alignas(16) volatile Receipt duke_analog_cadence_receipt={
    {0x454b5544,0x41434441,0x32445541,0x54504352},2,sizeof(Receipt),0,0,0,0,0,0,0,{}
}; }
static uint32_t completed, wrong, phase, produced;
static uint64_t ticks64(uint32_t lo,uint32_t hi) { return ((uint64_t)hi<<32)|lo; }
static void SDLCALL produce(void *,Uint8 *p,int n) {
    if(n!=4096||!p||((uintptr_t)p&1u)) { __atomic_add_fetch(&wrong,1u,__ATOMIC_RELAXED);return; }
    Sint16 *s=reinterpret_cast<Sint16 *>(p);
    for(unsigned i=0;i<1024;++i) {
        // Same fixed sample grid continuously across callbacks.
        s[2*i]=(phase%64u<32u)?512:-512;
        s[2*i+1]=(phase%96u<48u)?512:-512;
        phase=(phase+1u)%192u;
    }
    // Single callback writer; release publication without a locked RMW
    // that would itself introduce an extra WC drain into the test path.
    __atomic_store_n(&completed,++produced,__ATOMIC_RELEASE);
}
static bool point(Point &p) {
    LARGE_INTEGER q;
    // Point uses one callback count then derives frames; driver fields are
    // separately sampled while live and checked as a whole only after close.
    p.tick=GetTickCount();
    if(!QueryPerformanceCounter(&q)||q.QuadPart<0)return false;
    p.qlo=(uint32_t)q.QuadPart;p.qhi=(uint32_t)((uint64_t)q.QuadPart>>32);
    p.calls=__atomic_load_n(&completed,__ATOMIC_ACQUIRE);
    p.bad=__atomic_load_n(&wrong,__ATOMIC_ACQUIRE);
    if(p.calls>4000)return false;
    p.frames=p.calls*1024u;
    const volatile duke_sdl_audio_device_trace_t &d=duke_sdl_audio_device_trace;
    for(unsigned i=0;i<4;++i)p.driver[i]=__atomic_load_n(&d.magic[i],__ATOMIC_ACQUIRE);
    unsigned j=4;
#define WORD(f) p.driver[j++]=__atomic_load_n(&d.f,__ATOMIC_ACQUIRE)
    WORD(version);WORD(size);WORD(open_enter);WORD(hidden_alloc);WORD(sem_created);
    WORD(hal_init_return);WORD(buffers_allocated);WORD(buffer_alloc_failure);WORD(buffer_bytes);
    WORD(prequeued);WORD(play_return);WORD(open_return);WORD(hal_callback_enter);
    WORD(post_success);WORD(post_failure);WORD(wait_enter);WORD(wait_return);
    WORD(wait_success);WORD(wait_failure);WORD(getbuf);WORD(play_device_return);
    WORD(close_enter);WORD(close_return);WORD(last_post_result);WORD(last_wait_result);
    WORD(last_next_buffer);WORD(buffers_released);WORD(sem_destroyed);
#undef WORD
    return p.driver[0]==0x454b5544&&p.driver[1]==0x4c445341&&
        p.driver[2]==0x31545644&&p.driver[3]==0x54504352&&p.driver[4]==1&&p.driver[5]==128;
}
static uint32_t seq;
static void publish(unsigned i,const Cycle &r,uint32_t status) {
    volatile Receipt &p=duke_analog_cadence_receipt;
    __atomic_store_n(&p.sequence,++seq,__ATOMIC_SEQ_CST);
    p.cycle=i+1;
    const unsigned char *src=reinterpret_cast<const unsigned char *>(&r);
    volatile unsigned char *dst=reinterpret_cast<volatile unsigned char *>(&p.rows[i]);
    for(unsigned j=0;j<sizeof(r);++j)dst[j]=src[j];
    p.status=status;
    __atomic_store_n(&p.sequence,++seq,__ATOMIC_RELEASE);
}
[[noreturn]] static void hold(unsigned i,Cycle &r,uint32_t why) {
    r.hold=why;publish(i,r,2);for(;;)Sleep(100);
}
static bool closed(const Point &a,const Point &b) {
    // Driver counters refer to actual source calls/returns, never inferred
    // from sample rate. Both records are quiescent (before open/after close).
    const unsigned counts[]={6,7,8,9,10,11,13,14,15,16,17,18,19,20,21,22,23,24,25,26,30,31};
    for(unsigned k:counts)if(b.driver[k]<a.driver[k]||b.driver[k]-a.driver[k]>4002u)return false;
    const unsigned one[]={6,7,8,9,13,14,15,25,26,31};
    for(unsigned k:one)if(b.driver[k]-a.driver[k]!=1u)return false;
    if(b.driver[10]-a.driver[10]!=2u||b.driver[30]-a.driver[30]!=2u||
       b.driver[11]!=a.driver[11]||b.driver[12]!=4096||
       b.driver[18]!=a.driver[18]||b.driver[22]!=a.driver[22]||
       b.driver[27]||b.driver[28]||b.driver[29]>1u)return false;
    const uint32_t posts=b.driver[17]-a.driver[17], waits=b.driver[21]-a.driver[21];
    if(b.driver[16]-a.driver[16]!=posts||b.driver[19]-a.driver[19]!=waits||
       b.driver[20]-a.driver[20]!=waits||b.driver[23]-a.driver[23]!=waits||
       b.driver[24]-a.driver[24]!=waits||waits<b.calls)return false;
    // One extra prequeued source buffer may be genuinely drained before
    // reset; never claim it as an additional app callback.
    return posts>=waits&&posts-waits<=1u;
}
int main() {
    Cycle r={};
    LARGE_INTEGER f;
    if(!QueryPerformanceFrequency(&f)||f.QuadPart<=0||
       (uint64_t)f.QuadPart>UINT64_MAX/20u)hold(0,r,1);
    const uint64_t freq=(uint64_t)f.QuadPart;
    duke_analog_cadence_receipt.freqlo=(uint32_t)freq;
    duke_analog_cadence_receipt.freqhi=(uint32_t)(freq>>32);
    duke_analog_cadence_receipt.encoder=XVideoGetEncoderSettings();
    duke_analog_cadence_receipt.adapter=duke_analog_cadence_receipt.encoder&VIDEO_ADAPTER_MASK;
    if(duke_analog_cadence_receipt.adapter!=DUKEMP_TEST_AV_PACK)hold(0,r,2);
    for(unsigned i=0;i<2;++i) {
        r={};
        __atomic_store_n(&completed,0u,__ATOMIC_RELAXED);
        __atomic_store_n(&wrong,0u,__ATOMIC_RELAXED);phase=0;produced=0;
        if(!point(r.before_open))hold(i,r,3);
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0)hold(i,r,4);
        const char *name=SDL_GetCurrentAudioDriver();
        if(!name||strcmp(name,"xbox"))hold(i,r,5);
        SDL_AudioSpec want={},have={};want.freq=48000;want.format=AUDIO_S16LSB;
        want.channels=2;want.samples=1024;want.callback=produce;
        r.phase=1;publish(i,r,0);
        SDL_AudioDeviceID dev=SDL_OpenAudioDevice(nullptr,0,&want,&have,0);
        r.device=dev;r.rate=have.freq;r.format=have.format;r.channels=have.channels;
        r.samples=have.samples;r.size=have.size;
        if(!dev||r.rate!=48000||r.format!=AUDIO_S16LSB||r.channels!=2||
           r.samples!=1024||r.size!=4096||SDL_GetAudioDeviceStatus(dev)!=SDL_AUDIO_PAUSED)hold(i,r,6);
        SDL_PauseAudioDevice(dev,0);
        if(SDL_GetAudioDeviceStatus(dev)!=SDL_AUDIO_PLAYING||!point(r.start))hold(i,r,7);
        r.phase=2;r.latest=r.start;publish(i,r,0);
        for(;;) {
            if(!point(r.latest)||r.latest.bad||r.latest.calls<r.start.calls)hold(i,r,8);
            uint64_t now=ticks64(r.latest.qlo,r.latest.qhi), start=ticks64(r.start.qlo,r.start.qhi);
            if(now<start)hold(i,r,9);
            // Raw SDK GetTickCount units; only a nominal millisecond
            // bound for the test. No clock calibration implied.
            uint32_t ms=r.latest.tick-r.start.tick;
            uint64_t q=now-start;
            publish(i,r,0);
            // The smaller clock's completion never substitutes for genuine
            // progress. Both elapsed time sources are exported independently.
            if((ms>=10000u||q>=10u*freq)&&r.latest.calls-r.start.calls>=120u)break;
            if(ms>=20000u||q>=20u*freq||r.latest.calls>=4000u)hold(i,r,10);
            Sleep(50);
        }
        SDL_PauseAudioDevice(dev,1);
        r.paused=(SDL_GetAudioDeviceStatus(dev)==SDL_AUDIO_PAUSED);
        if(!r.paused||!point(r.paused_at)||r.paused_at.bad)hold(i,r,11);
        r.phase=3;publish(i,r,0);
        SDL_CloseAudioDevice(dev);r.closed=1;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        r.quit=!(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO);
        r.phase=4;
        if(!point(r.after_close)||!r.quit||r.after_close.bad||
           r.after_close.calls!=r.paused_at.calls||!closed(r.before_open,r.after_close))hold(i,r,12);
        publish(i,r,i==1?1u:0u);
    }
    for(;;)Sleep(100);
}
