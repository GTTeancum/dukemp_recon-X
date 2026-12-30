#include <windows.h>
#include <SDL.h>
#include <stdint.h>
#include <string.h>
#include <hal/video.h>

#ifndef DUKEMP_TEST_AV_PACK
#error define DUKEMP_TEST_AV_PACK for the real composite or HDTV fixture cable
#endif
static_assert(DUKEMP_TEST_AV_PACK==AV_PACK_STANDARD||DUKEMP_TEST_AV_PACK==AV_PACK_HDTV,"fixture cable must be standard or HDTV");

struct Cycle {
    uint32_t phase, hold, device, rate, format, channels, samples, size;
    uint32_t elapsed, callbacks, bytes, words, bad, closed, quit, paused;
};
struct Receipt {
    uint32_t magic[4], version, size, seq, status, adapter, encoder, cycle;
    Cycle rows[2];
};
static_assert(sizeof(Cycle)==64,"cycle ABI");
static_assert(sizeof(Receipt)==172,"receipt ABI");
extern "C" volatile Receipt g_standard_av_sustain_receipt = {
    {0x44554b45,0x41565354,0x53555331,0x54544d52},
    1,sizeof(Receipt),0,0,0,0,0,{}
};
static SDL_atomic_t calls, bytes, words, bad;
static void SDLCALL produce(void *, Uint8 *p, int n) {
    if (n>0) SDL_memset(p,0,(size_t)n);
    if (n!=4096) { SDL_AtomicAdd(&bad,1); return; }
    const Sint16 impulse[4]={256,256,-256,-256};
    SDL_memcpy(p,impulse,sizeof(impulse));
    SDL_AtomicAdd(&bytes,n);
    SDL_AtomicAdd(&words,4);
    SDL_AtomicAdd(&calls,1);
}
static void publish(unsigned i, const Cycle &r, uint32_t status) {
    volatile Receipt &p=g_standard_av_sustain_receipt;
    p.seq=p.seq+1;
    SDL_MemoryBarrierRelease();
    p.cycle=i+1;
    volatile unsigned char *out=reinterpret_cast<volatile unsigned char *>(&p.rows[i]);
    const unsigned char *in=reinterpret_cast<const unsigned char *>(&r);
    for(unsigned n=0;n<sizeof(Cycle);++n) out[n]=in[n];
    p.status=status;
    SDL_MemoryBarrierRelease();
    p.seq=p.seq+1;
}
static void snap(Cycle &r, uint32_t t) {
    r.elapsed=GetTickCount()-t;
    r.callbacks=(uint32_t)SDL_AtomicGet(&calls);
    r.bytes=(uint32_t)SDL_AtomicGet(&bytes);
    r.words=(uint32_t)SDL_AtomicGet(&words);
    r.bad=(uint32_t)SDL_AtomicGet(&bad);
}
[[noreturn]] static void hold(unsigned i,Cycle &r,uint32_t why) {
    r.hold=why; publish(i,r,2);
    for(;;) Sleep(100);
}
int main() {
    Cycle r={};
    g_standard_av_sustain_receipt.encoder=XVideoGetEncoderSettings();
    g_standard_av_sustain_receipt.adapter=g_standard_av_sustain_receipt.encoder&VIDEO_ADAPTER_MASK;
    if(g_standard_av_sustain_receipt.adapter!=DUKEMP_TEST_AV_PACK) hold(0,r,1);
    for(unsigned i=0;i<2;++i) {
        r={};
        SDL_AtomicSet(&calls,0);SDL_AtomicSet(&bytes,0);
        SDL_AtomicSet(&words,0);SDL_AtomicSet(&bad,0);
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0) hold(i,r,2);
        const char *driver=SDL_GetCurrentAudioDriver();
        if(!driver||strcmp(driver,"xbox")) hold(i,r,3);
        SDL_AudioSpec want={}, have={};
        want.freq=48000;want.format=AUDIO_S16LSB;want.channels=2;
        want.samples=1024;want.callback=produce;
        r.phase=1;publish(i,r,0);
        SDL_AudioDeviceID dev=SDL_OpenAudioDevice(nullptr,0,&want,&have,0);
        r.device=dev;r.rate=have.freq;r.format=have.format;
        r.channels=have.channels;r.samples=have.samples;r.size=have.size;
        if(!dev||r.rate!=48000||r.format!=AUDIO_S16LSB||
           r.channels!=2||r.samples!=1024||r.size!=4096) hold(i,r,4);
        if(SDL_GetAudioDeviceStatus(dev)!=SDL_AUDIO_PAUSED) hold(i,r,5);
        uint32_t t=GetTickCount();
        SDL_PauseAudioDevice(dev,0);
        if(SDL_GetAudioDeviceStatus(dev)!=SDL_AUDIO_PLAYING) hold(i,r,6);
        r.phase=2;
        for(;;) {
            snap(r,t);publish(i,r,0);
            if(r.bad) hold(i,r,7);
            if(r.elapsed>=3000&&r.callbacks>=120) break;
            if(r.elapsed>=8000) hold(i,r,8);
            Sleep(20);
        }
        SDL_PauseAudioDevice(dev,1);
        snap(r,t);
        r.paused=(SDL_GetAudioDeviceStatus(dev)==SDL_AUDIO_PAUSED);
        if(!r.paused||r.bad||r.callbacks<120||r.bytes!=r.callbacks*4096u||
           r.words!=r.callbacks*4u) hold(i,r,9);
        r.phase=3;publish(i,r,0); // genuine close in flight
        SDL_CloseAudioDevice(dev);
        r.closed=1;r.phase=4;publish(i,r,0);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        r.quit=(!(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO));
        if(!r.quit) hold(i,r,10);
        r.phase=5;publish(i,r,i==1?1u:0u);
    }
    for(;;) Sleep(100);
}
