// Read-only observation of SDL's actual own playback thread. Never changes
// callback, device, PCM, semaphore, DMA, thread priority or scheduling.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include "xbox_sdl_audio_thread_trace.h"
static_assert(sizeof(port_xbox_sdl_audio_thread_receipt_t)==128,"SDK thread receipt layout");
extern "C" {
alignas(16) volatile port_xbox_sdl_audio_thread_receipt_t duke_xbox_sdl_audio_thread_receipt={
    {0x454b5544,0x54445541,0x314c4453,0x54504352},1,sizeof(port_xbox_sdl_audio_thread_receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
namespace {
volatile uint32_t busy;
bool active;
}
extern "C" void port_xbox_sdl_audio_thread_trace(unsigned device,unsigned phase,int argument)
{
    volatile port_xbox_sdl_audio_thread_receipt_t &r=duke_xbox_sdl_audio_thread_receipt;
    if (__atomic_exchange_n(&busy,1,__ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&r.dropped,1,__ATOMIC_RELAXED);return;
    }
    const uint32_t tid=GetCurrentThreadId();
    // One actual source playback thread owns this bounded receipt. Other
    // simultaneous owners are counted as omitted, not merged into it.
    if ((phase==SDL_AUDIO_TRACE_ENTER && active) ||
        (phase!=SDL_AUDIO_TRACE_ENTER && (!active || device!=r.device || tid!=r.thread_id))) {
        __atomic_add_fetch(&r.dropped,1,__ATOMIC_RELAXED);
        __atomic_store_n(&busy,0,__ATOMIC_RELEASE);return;
    }
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    uint32_t local;
    const uintptr_t marker=(uintptr_t)&local;
    if (phase==SDL_AUDIO_TRACE_ENTER) {
        const PKTHREAD t=KeGetCurrentThread();
        const uintptr_t low=t?(uintptr_t)t->StackLimit:0, high=t?(uintptr_t)t->StackBase:0;
        r.device=device;r.thread_id=tid;r.stack_limit=(uint32_t)low;r.stack_base=(uint32_t)high;
        r.stack_size=high>low?(uint32_t)(high-low):0;
        ++r.epochs;active=true;
    }
    r.stack_local=(uint32_t)marker;
    r.stack_valid=r.stack_limit!=0 && r.stack_base>r.stack_limit &&
        marker>=r.stack_limit && marker<r.stack_base;
    r.phase=phase;r.argument=argument;
    switch(phase) {
    case SDL_AUDIO_TRACE_ENTER: ++r.entered;break;
    case SDL_AUDIO_TRACE_LOOP: ++r.loops;break;
    case SDL_AUDIO_TRACE_LOCK_BEGIN: ++r.lock_begin;break;
    case SDL_AUDIO_TRACE_LOCK_RETURN: ++r.lock_return;break;
    case SDL_AUDIO_TRACE_PAUSED_BUFFER: ++r.paused_buffers;break;
    case SDL_AUDIO_TRACE_CALLBACK_BEGIN: ++r.callback_begin;break;
    case SDL_AUDIO_TRACE_CALLBACK_RETURN: ++r.callback_return;break;
    case SDL_AUDIO_TRACE_PLAY_BEGIN: ++r.play_begin;break;
    case SDL_AUDIO_TRACE_PLAY_RETURN: ++r.play_return;break;
    case SDL_AUDIO_TRACE_WAIT_BEGIN: ++r.wait_begin;break;
    case SDL_AUDIO_TRACE_WAIT_RETURN: ++r.wait_return;break;
    case SDL_AUDIO_TRACE_GETBUF_BEGIN: ++r.getbuf_begin;break;
    case SDL_AUDIO_TRACE_GETBUF_RETURN: ++r.getbuf_return;break;
    case SDL_AUDIO_TRACE_EXIT: ++r.returned;active=false;break;
    default: break;
    }
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
    __atomic_store_n(&busy,0,__ATOMIC_RELEASE);
}
