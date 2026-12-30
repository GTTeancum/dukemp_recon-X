// Genuine SDK playback-thread metadata only; no sample inspection.
#ifndef DUKEMP_XBOX_SDL_AUDIO_THREAD_TRACE_H
#define DUKEMP_XBOX_SDL_AUDIO_THREAD_TRACE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void port_xbox_sdl_audio_thread_trace(unsigned device,unsigned phase,int argument);
#ifdef __cplusplus
}
#endif
enum port_xbox_sdl_audio_phase {
    SDL_AUDIO_TRACE_ENTER=1, SDL_AUDIO_TRACE_INIT_BEGIN=2, SDL_AUDIO_TRACE_INIT_RETURN=3,
    SDL_AUDIO_TRACE_LOOP=4, SDL_AUDIO_TRACE_LOCK_BEGIN=5, SDL_AUDIO_TRACE_LOCK_RETURN=6,
    SDL_AUDIO_TRACE_PAUSED_BUFFER=7, SDL_AUDIO_TRACE_CALLBACK_BEGIN=8,
    SDL_AUDIO_TRACE_CALLBACK_RETURN=9, SDL_AUDIO_TRACE_UNLOCK_RETURN=10,
    SDL_AUDIO_TRACE_PLAY_BEGIN=11, SDL_AUDIO_TRACE_PLAY_RETURN=12,
    SDL_AUDIO_TRACE_WAIT_BEGIN=13, SDL_AUDIO_TRACE_WAIT_RETURN=14,
    SDL_AUDIO_TRACE_WORK_DELAY=15, SDL_AUDIO_TRACE_LOOP_EXIT=16,
    SDL_AUDIO_TRACE_DEINIT_RETURN=17, SDL_AUDIO_TRACE_EXIT=18,
    SDL_AUDIO_TRACE_GETBUF_BEGIN=19, SDL_AUDIO_TRACE_GETBUF_RETURN=20
};
struct port_xbox_sdl_audio_thread_receipt_t {
    uint32_t magic[4],version,size,sequence,device,phase,thread_id,
        stack_limit,stack_base,stack_local,stack_size,stack_valid,epochs,
        entered,returned,loops,paused_buffers,callback_begin,callback_return,
        play_begin,play_return,wait_begin,wait_return,lock_begin,lock_return,
        getbuf_begin,getbuf_return;
    int32_t argument;
    uint32_t dropped;
};
#ifdef __cplusplus
extern "C" volatile port_xbox_sdl_audio_thread_receipt_t duke_xbox_sdl_audio_thread_receipt;
#endif
#endif
