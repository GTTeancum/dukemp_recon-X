// Isolated actual SDL2/NXDK audio-device probe with no shared mixer/codec.
// This uses only a short nonmusical diagnostic impulse. If the hardware
// produces no callback, publish a bounded hold without hanging on join.
#include <windows.h>
#include <SDL.h>
#include <stdint.h>
#include <string.h>

struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold;
    uint32_t device,rate,format,channels,samples,driver_is_xbox,playing,
             elapsed_ms,callbacks,bytes,nonzero_samples,initial_callbacks,closed;
};
static_assert(sizeof(receipt_t)==92,"receipt width");
extern "C" {
alignas(16) volatile receipt_t duke_sdl2_audio_probe={
    {0x454b5544,0x324c4453,0x31445541,0x54504352},1,sizeof(receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
static SDL_atomic_t callbacks,bytes,nonzero;
static void SDLCALL mix(void *,Uint8 *stream,int count)
{
    if (count<=0) return;
    SDL_memset(stream,0,(size_t)count);
    // One bipolar click on the first real callback, not a song.
    if (SDL_AtomicGet(&callbacks)==0 && count>=256) {
        Sint16 *pcm=(Sint16 *)stream;
        for(int i=0;i<128;++i) pcm[i]=i<64?8000:-8000;
        SDL_AtomicAdd(&nonzero,128);
    }
    SDL_AtomicAdd(&bytes,count);
    SDL_AtomicAdd(&callbacks,1);
}
static void publish(uint32_t status)
{
    static uint32_t seq;
    __atomic_store_n(&duke_sdl2_audio_probe.sequence,++seq,__ATOMIC_SEQ_CST);
    duke_sdl2_audio_probe.status=status;
    duke_sdl2_audio_probe.callbacks=SDL_AtomicGet(&callbacks);
    duke_sdl2_audio_probe.bytes=SDL_AtomicGet(&bytes);
    duke_sdl2_audio_probe.nonzero_samples=SDL_AtomicGet(&nonzero);
    __atomic_store_n(&duke_sdl2_audio_probe.sequence,++seq,__ATOMIC_RELEASE);
}
int main()
{
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)!=0) {
        duke_sdl2_audio_probe.hold=1; publish(2);
        for (;;) Sleep(1000);
    }
    duke_sdl2_audio_probe.checks=1;
    SDL_AudioSpec want,have;
    SDL_zero(want);SDL_zero(have);
    want.freq=48000;want.format=AUDIO_S16LSB;want.channels=2;want.samples=1024;want.callback=mix;
    SDL_AudioDeviceID dev=SDL_OpenAudioDevice(nullptr,0,&want,&have,0);
    duke_sdl2_audio_probe.device=dev;
    duke_sdl2_audio_probe.rate=have.freq;duke_sdl2_audio_probe.format=have.format;
    duke_sdl2_audio_probe.channels=have.channels;duke_sdl2_audio_probe.samples=have.samples;
    const char *driver=SDL_GetCurrentAudioDriver();
    duke_sdl2_audio_probe.driver_is_xbox=driver&&!strcmp(driver,"xbox");
    if(!dev||!duke_sdl2_audio_probe.driver_is_xbox||have.freq!=48000||
       have.format!=AUDIO_S16LSB||have.channels!=2||!have.samples) {
        duke_sdl2_audio_probe.hold=2;publish(2);
        for (;;) Sleep(1000);
    }
    duke_sdl2_audio_probe.checks=2;
    duke_sdl2_audio_probe.initial_callbacks=SDL_AtomicGet(&callbacks);
    SDL_PauseAudioDevice(dev,0);
    duke_sdl2_audio_probe.playing=SDL_GetAudioDeviceStatus(dev)==SDL_AUDIO_PLAYING;
    if(!duke_sdl2_audio_probe.playing) {
        duke_sdl2_audio_probe.hold=3;publish(2);
        for (;;) Sleep(1000);
    }
    duke_sdl2_audio_probe.checks=3;
    uint32_t start=GetTickCount();
    while(SDL_AtomicGet(&callbacks)<2 && GetTickCount()-start<3000) {
        duke_sdl2_audio_probe.elapsed_ms=GetTickCount()-start;
        publish(0); // real progress snapshot, not terminal
        Sleep(20);
    }
    duke_sdl2_audio_probe.elapsed_ms=GetTickCount()-start;
    if(SDL_AtomicGet(&callbacks)<2 || !SDL_AtomicGet(&nonzero)) {
        // Device returned open/playing, but actual callback/PCM progress did
        // not qualify. Keep terminal evidence before any driver join.
        duke_sdl2_audio_probe.hold=4;publish(2);
        for (;;) Sleep(1000);
    }
    duke_sdl2_audio_probe.checks=4;publish(3); // real callbacks, close pending
    SDL_CloseAudioDevice(dev);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    duke_sdl2_audio_probe.closed=1;
    duke_sdl2_audio_probe.checks=5;publish(1);
    for (;;) Sleep(1000);
}
