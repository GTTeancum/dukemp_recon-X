// Test-only include appended to exact existing app audio source, with only the
// independently scoped stack selector changed to 256 KiB in this test copy.
// Actual SDL2 device and production mix, synthetic nonmusical pulses only.
#if !defined(DUKEMP_XBOX) || !defined(DUKEMP_XBOX_AUDIO_THREAD_TRACE) || !defined(DUKEMP_TEST_AV_PACK)
#error Native app sustained probe requires exact target and actual cable
#endif
#include <hal/video.h>
static_assert(DUKEMP_TEST_AV_PACK==AV_PACK_STANDARD||DUKEMP_TEST_AV_PACK==AV_PACK_HDTV,"actual fixture cable");

namespace app_sustain {
struct row_t {
    uint32_t phase,hold,device,rate,format,channels,samples,bytes,
        elapsed,entered,returned,frames,posts,tid,epoch,stack_size,lower,upper,
        min_sample,margin,paused,closed,quit,drained,before,live,after;
};
struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,encoder,adapter,cycle;
    row_t rows[2];
};
static_assert(sizeof(receipt_t)==260,"app sustain ABI");
}
extern "C" {
alignas(16) volatile app_sustain::receipt_t duke_app_mix_sustain={
    {0x454b5544,0x5358494d,0x314b5453,0x54504352},1,sizeof(app_sustain::receipt_t),0,0,0,0,0,{}
};
}
namespace app_sustain {
static port_voice_t v;
static port_sound_t sound;
static Sint16 pulse[1024];
static uint32_t seq;
void publish(unsigned i,const row_t &r,uint32_t status) {
    auto &o=duke_app_mix_sustain;
    __atomic_store_n(&o.sequence,++seq,__ATOMIC_SEQ_CST);
    o.cycle=i+1;o.status=status;
    const unsigned char *s=(const unsigned char *)&r;
    volatile unsigned char *d=(volatile unsigned char *)&o.rows[i];
    for(unsigned j=0;j<sizeof(r);++j)d[j]=s[j];
    __atomic_store_n(&o.sequence,++seq,__ATOMIC_RELEASE);
}
[[noreturn]] void hold(unsigned i,row_t &r,unsigned why) {
    r.hold=why;publish(i,r,2);
    for(;;)Sleep(100);
}
bool snapshot(port_xbox_audio_thread_receipt_t &out) {
    auto &s=duke_xbox_mix_thread_receipt;
    for(unsigned tries=0;tries<32;++tries) {
        uint32_t a=__atomic_load_n(&s.sequence,__ATOMIC_ACQUIRE);
        if(a&1u)continue;
        const volatile unsigned char *src=(const volatile unsigned char *)&s;
        unsigned char *dst=(unsigned char *)&out;
        for(unsigned i=0;i<sizeof(out);++i)dst[i]=src[i];
        if(a==out.sequence&&a==__atomic_load_n(&s.sequence,__ATOMIC_ACQUIRE))return true;
    }
    return false;
}
bool pages(uint32_t &n) {
    MM_STATISTICS s={};s.Length=sizeof(s);
    if(!NT_SUCCESS(MmQueryStatistics(&s))||!s.TotalPhysicalPages||s.AvailablePages>s.TotalPhysicalPages)return false;
    n=s.AvailablePages;return true;
}
void prepare() {
    SDL_memset(&v,0,sizeof(v));sound={};
    SDL_memset(pulse,0,sizeof(pulse));pulse[0]=256;pulse[1]=-256;
    sound.channels=1;sound.rate=48000;sound.frames=sound.length=1024;
    sound.all={nullptr,pulse,1024,0,1024};
    v.sound=&sound;v.from=&sound.all;v.playing=true;v.loop=true;v.step=1.0f;v.part=1.0f;
    v.gain[0]=v.gain[1]=v.now[0]=v.now[1]=1.0f;
    voices=&v;SDL_SetAtomicInt(&silent,0);
}
bool observe(row_t &r,const port_xbox_audio_thread_receipt_t &base,
             const port_xbox_audio_thread_receipt_t &s) {
    if(s.entered<base.entered||s.returned<base.returned||s.frames<base.frames||
       s.auxiliary<base.auxiliary)return false;
    r.entered=s.entered-base.entered;r.returned=s.returned-base.returned;
    r.frames=s.frames-base.frames;r.posts=s.auxiliary-base.auxiliary;
    if(!r.entered)return true;
    r.tid=s.thread_id;r.epoch=s.identity_epochs;r.stack_size=s.stack_size;
    r.lower=s.stack_limit;r.upper=s.stack_base;
    if(!r.min_sample||s.stack_local<r.min_sample)r.min_sample=s.stack_local;
    if(r.min_sample<r.lower||r.min_sample>=r.upper)return false;
    r.margin=r.min_sample-r.lower;
    return s.stack_valid&&r.tid&&r.upper>r.lower&&r.upper-r.lower==256u*1024u&&
           r.stack_size==256u*1024u&&r.margin>=128u*1024u;
}
}
unsigned int (*port_work)(void (*)(void *),void*,const char*);
void (*port_aside)(void (*)());
int main() {
    using namespace app_sustain;
    auto &out=duke_app_mix_sustain;row_t r={};
    out.encoder=XVideoGetEncoderSettings();out.adapter=out.encoder&VIDEO_ADAPTER_MASK;
    if(out.adapter!=DUKEMP_TEST_AV_PACK||output||thread||wake||voices||sounds||kept||port_trace_on)hold(0,r,1);
    for(unsigned i=0;i<2;++i) {
        r={};port_xbox_audio_thread_receipt_t base={},s={};
        if(!snapshot(base)||SDL_InitSubSystem(SDL_INIT_AUDIO)!=0)hold(i,r,2);
        const char *driver=SDL_GetCurrentAudioDriver();
        if(!driver||strcmp(driver,"xbox"))hold(i,r,3);
        if(!(wake=SDL_CreateSemaphore(0)))hold(i,r,4);
        prepare();SDL_AudioSpec want={},have={};
        want.freq=48000;want.format=AUDIO_S16LSB;want.channels=2;want.samples=1024;want.callback=mix;
        if(!pages(r.before))hold(i,r,5);
        r.phase=1;publish(i,r,0);
        output=SDL_OpenAudioDevice(nullptr,0,&want,&have,0);
        r.device=output;r.rate=have.freq;r.format=have.format;r.channels=have.channels;r.samples=have.samples;r.bytes=have.size;
        if(!output||r.rate!=48000||r.format!=AUDIO_S16LSB||r.channels!=2||
           r.samples!=1024||r.bytes!=4096||SDL_GetAudioDeviceStatus(output)!=SDL_AUDIO_PAUSED)hold(i,r,6);
        if(!pages(r.live))hold(i,r,7);
        const uint32_t t=GetTickCount();SDL_PauseAudioDevice(output,0);
        if(SDL_GetAudioDeviceStatus(output)!=SDL_AUDIO_PLAYING)hold(i,r,8);
        r.phase=2;
        for(;;) {
            if(snapshot(s)&&!observe(r,base,s))hold(i,r,9);
            r.elapsed=GetTickCount()-t;publish(i,r,0);
            if(r.elapsed>=3000&&r.returned>=120)break;
            if(r.elapsed>=8000)hold(i,r,10);
            Sleep(20);
        }
        SDL_PauseAudioDevice(output,1);r.paused=SDL_GetAudioDeviceStatus(output)==SDL_AUDIO_PAUSED;
        if(!r.paused)hold(i,r,11);
        r.phase=3;publish(i,r,0);SDL_CloseAudioDevice(output);output=0;r.closed=1;
        if(!snapshot(s)||!observe(r,base,s)||r.entered!=r.returned||r.returned<120||
           r.frames!=r.returned*1024u||r.posts!=r.returned||s.phase!=MIX_RETURN)hold(i,r,12);
        while(SDL_SemTryWait(wake)==0)++r.drained;
        if(r.drained!=r.posts)hold(i,r,13);
        voices=nullptr;SDL_DestroySemaphore(wake);wake=nullptr;SDL_QuitSubSystem(SDL_INIT_AUDIO);
        r.quit=!(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO);
        if(!r.quit||!pages(r.after))hold(i,r,14);
        r.phase=4;publish(i,r,i==1?1u:0u);
    }
    for(;;)Sleep(100);
}
