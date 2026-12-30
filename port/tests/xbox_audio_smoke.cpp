// Actual native SDK AC97 callback/voice mechanism with generated diagnostic
// nonmusical impulses (not original audio). Receipts contain counts only.
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "port.h"
#include "xbox_audio_receipt.h"
#include "audio_probe_data.h"

unsigned int (*port_work)(void (*)(void *),void*,const char*);
void (*port_aside)(void (*)());
struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold;
    uint32_t device,rate,format,channels,block_samples,initial_callbacks,
             wav_frames,wav_rate,wav_pos,wav_callbacks,wav_nonzero,
             ogg_frames,ogg_rate,ogg_pos,ogg_callbacks,ogg_nonzero,
             silence_pos,silence_nonzero,closed_device,final_callbacks,final_frames,
             final_nonzero,stopped_callbacks;
};
static_assert(sizeof(receipt_t)==132,"receipt width");
extern "C" {
alignas(16) volatile receipt_t duke_audio_receipt={
    {0x454b5544,0x4f494455,0x31434d50,0x54504352},1,sizeof(receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
static bool ck(bool ok) {
    if(ok) duke_audio_receipt.checks++;
    return ok;
}
static bool wait_done(port_voice_t *v) {
    for (unsigned i=0;i<400;i++) {
        if (!port_voice_playing(v)) return true;
        Sleep(10);
    }
    return false;
}
static bool clip(const unsigned char *bytes,int size,bool ogg) {
    port_sound_t *sound=port_sound_new(bytes,size);
    if (!ck(sound!=nullptr)) return false;
    port_voice_t *voice=port_voice_new(sound);
    if (!ck(voice!=nullptr)) return false;
    int rate,frames,pos;
    port_voice_info(voice,&rate,&frames,&pos);
    if (ogg) {
        duke_audio_receipt.ogg_rate=rate; duke_audio_receipt.ogg_frames=frames;
    } else {
        duke_audio_receipt.wav_rate=rate; duke_audio_receipt.wav_frames=frames;
    }
    if (!ck(rate==(ogg?24000:48000)&&frames==(ogg?2400:4800)&&pos==0)) return false;
    port_xbox_audio_receipt_t before,after;
    port_xbox_audio_receipt(&before);
    port_voice_gain(voice,0.5f,0.5f);
    port_voice_play(voice,true,false);
    if (!ck(wait_done(voice))) return false;
    port_voice_info(voice,&rate,&frames,&pos);
    port_xbox_audio_receipt(&after);
    if (ogg) {
        duke_audio_receipt.ogg_pos=pos; duke_audio_receipt.ogg_callbacks=after.callbacks-before.callbacks;
        duke_audio_receipt.ogg_nonzero=after.nonzero_samples-before.nonzero_samples;
    } else {
        duke_audio_receipt.wav_pos=pos; duke_audio_receipt.wav_callbacks=after.callbacks-before.callbacks;
        duke_audio_receipt.wav_nonzero=after.nonzero_samples-before.nonzero_samples;
    }
    if (!ck(pos>=frames&&after.callbacks>before.callbacks&&after.nonzero_samples>before.nonzero_samples)) return false;
    if (ogg) {
        // Actual shared voice continues progressing during real mute.
        port_sound_silence(true);
        port_voice_seek(voice,0);
        port_xbox_audio_receipt(&before);
        port_voice_play(voice,true,false);
        if (!ck(wait_done(voice))) return false;
        port_voice_info(voice,&rate,&frames,&pos);
        port_xbox_audio_receipt(&after);
        duke_audio_receipt.silence_pos=pos;
        duke_audio_receipt.silence_nonzero=after.nonzero_samples-before.nonzero_samples;
        if (!ck(pos>=frames&&after.nonzero_samples==before.nonzero_samples)) return false;
        port_sound_silence(false);
    }
    port_voice_delete(voice);
    port_sound_delete(sound);
    return true;
}
static bool run() {
    if (!ck(port_sound_open(44100)==nullptr)) return false;
    if (!ck(!strcmp(port_sound_driver(),"xbox"))) return false;
    port_xbox_audio_receipt_t a;
    for (int i=0;i<200;i++) {
        port_xbox_audio_receipt(&a);
        if (a.callbacks) break;
        Sleep(10);
    }
    duke_audio_receipt.device=a.device; duke_audio_receipt.rate=a.rate;
    duke_audio_receipt.format=a.format; duke_audio_receipt.channels=a.channels;
    duke_audio_receipt.block_samples=a.block_samples; duke_audio_receipt.initial_callbacks=a.callbacks;
    if (!ck(a.device&&a.rate==48000&&a.format==0x8010&&a.channels==2&&a.block_samples&&a.callbacks)) return false;
    if (!clip(probe_wav,sizeof(probe_wav),false)) return false;
    if (!clip(probe_ogg,sizeof(probe_ogg),true)) return false;
    port_sound_close();
    port_xbox_audio_receipt(&a);
    duke_audio_receipt.closed_device=a.device; duke_audio_receipt.final_callbacks=a.callbacks;
    duke_audio_receipt.final_frames=a.frames; duke_audio_receipt.final_nonzero=a.nonzero_samples;
    if (!ck(a.device==0&&!strcmp(port_sound_driver(),"none"))) return false;
    Sleep(100);
    port_xbox_audio_receipt_t after;
    port_xbox_audio_receipt(&after);
    duke_audio_receipt.stopped_callbacks=after.callbacks;
    return ck(after.callbacks==a.callbacks);
}
int main() {
    bool pass=run();
    if (!pass) port_sound_close();
    duke_audio_receipt.status=pass?1:2;
    duke_audio_receipt.hold=pass?0:duke_audio_receipt.checks+1;
    __sync_synchronize();
    duke_audio_receipt.sequence=1;
    for (;;) Sleep(1000);
}
