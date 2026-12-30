// Optional native audio thread telemetry. No audio sample, file, voice,
// engine pointer, or unknown stack memory is read or recorded.
#ifndef DUKEMP_XBOX_AUDIO_THREADS_H
#define DUKEMP_XBOX_AUDIO_THREADS_H

#include <stdint.h>

struct port_xbox_audio_thread_receipt_t {
    uint32_t magic[4],version,size,sequence,role,phase,thread_id,
        stack_limit,stack_base,stack_local,stack_size,stack_valid,identity_epochs,
        entered,returned,work_started,work_returned,frames,
        wait_started,wait_returned,drained,lock_started,lock_returned,
        decode_started,decode_returned,cache_bytes,cache_peak;
    int32_t phase_arg;
    uint32_t auxiliary;
};
static_assert(sizeof(port_xbox_audio_thread_receipt_t)==128,"audio thread receipt layout");

enum port_xbox_audio_phase_t : uint32_t {
    MIX_ENTER=1, MIX_BLOCK_BEGIN=2, MIX_FRAMES_RETURN=3, MIX_BLOCK_RETURN=4,
    MIX_POSITIONS_BEGIN=5, MIX_POSITIONS_RETURN=6, MIX_RETURN=7, MIX_EMPTY_RETURN=8,
    WORK_ENTER=16, WORK_WAIT_BEGIN=17, WORK_WAIT_RETURN=18, WORK_DRAIN_ONE=19,
    WORK_GO_BEGIN=20, WORK_LOCK_BEGIN=21, WORK_LOCK_RETURN=22,
    WORK_DECODE_BEGIN=23, WORK_DECODE_RETURN=24, WORK_GO_FALSE=25,
    WORK_GO_TRUE=26, WORK_EXIT=27
};

#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_AUDIO_THREAD_TRACE)
extern "C" {
extern volatile port_xbox_audio_thread_receipt_t duke_xbox_mix_thread_receipt;
extern volatile port_xbox_audio_thread_receipt_t duke_xbox_decoder_thread_receipt;
}
#endif
#endif
