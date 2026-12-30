// Independent documented NXDK XAudio API probe. No SDL, codec or game input.
// Only real callback delivery counts; no direct hardware register access,
// manual interrupt, synthetic completion or simulated signal.
#include <windows.h>
#include <hal/audio.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <string.h>

struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold;
    uint32_t allocated,submitted,bytes_per_buffer,click_samples,
             callbacks,elapsed_ms,cleanup,buffer0,buffer1,buffer2;
};
static_assert(sizeof(receipt_t)==80,"receipt width");
extern "C" {
alignas(16) volatile receipt_t duke_hal_audio_probe={
    {0x454b5544,0x4c414841,0x31445541,0x54504352},1,sizeof(receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
static volatile long callbacks;
static void complete(void *,void *data)
{
    // SDK callback runs at DPC level: integer increment only.
    if(data==(void *)&callbacks) InterlockedIncrement(&callbacks);
}
static void publish(uint32_t status)
{
    static uint32_t seq;
    __atomic_store_n(&duke_hal_audio_probe.sequence,++seq,__ATOMIC_SEQ_CST);
    duke_hal_audio_probe.status=status;
    duke_hal_audio_probe.callbacks=(uint32_t)callbacks;
    __atomic_store_n(&duke_hal_audio_probe.sequence,++seq,__ATOMIC_RELEASE);
}
int main()
{
    constexpr unsigned bytes=4096;
    unsigned char *buf[3]={};
    duke_hal_audio_probe.bytes_per_buffer=bytes;
    for(unsigned i=0;i<3;++i) {
        buf[i]=(unsigned char *)MmAllocateContiguousMemoryEx(bytes,0,0xffffffffu,0,PAGE_READWRITE|PAGE_WRITECOMBINE);
        if(!buf[i]) {
            for(unsigned j=0;j<i;++j) MmFreeContiguousMemory(buf[j]);
            duke_hal_audio_probe.hold=1;publish(2);
            for (;;) Sleep(1000);
        }
        memset(buf[i],0,bytes);
        duke_hal_audio_probe.allocated++;
    }
    duke_hal_audio_probe.buffer0=(uint32_t)(uintptr_t)buf[0];
    duke_hal_audio_probe.buffer1=(uint32_t)(uintptr_t)buf[1];
    duke_hal_audio_probe.buffer2=(uint32_t)(uintptr_t)buf[2];
    duke_hal_audio_probe.checks=1;
    // A bounded nonmusical bipolar diagnostic click in one actual buffer.
    int16_t *pcm=(int16_t *)buf[0];
    for(unsigned i=0;i<128;++i) pcm[i]=i<64?8000:-8000;
    duke_hal_audio_probe.click_samples=128;
    XAudioInit(16,2,complete,(void *)&callbacks);
    for(unsigned i=0;i<3;++i) {
        XAudioProvideSamples(buf[i],bytes,FALSE);
        duke_hal_audio_probe.submitted++;
    }
    XAudioPlay();
    duke_hal_audio_probe.checks=2;
    uint32_t start=GetTickCount();
    while(callbacks<2 && GetTickCount()-start<3000) {
        duke_hal_audio_probe.elapsed_ms=GetTickCount()-start;
        publish(0);
        Sleep(20);
    }
    duke_hal_audio_probe.elapsed_ms=GetTickCount()-start;
    if(callbacks<2) {
        // Don't free in-flight native buffers or claim completion.
        duke_hal_audio_probe.hold=3;publish(2);
        for (;;) Sleep(1000);
    }
    duke_hal_audio_probe.checks=3;publish(3);
    XAudioPause();
    XAudioInit(16,2,nullptr,nullptr);
    for(auto p:buf) MmFreeContiguousMemory(p);
    duke_hal_audio_probe.cleanup=1;
    duke_hal_audio_probe.checks=4;publish(1);
    for (;;) Sleep(1000);
}
