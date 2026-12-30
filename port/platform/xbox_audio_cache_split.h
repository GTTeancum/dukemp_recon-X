// Optional metadata-only cache inventory, sampled by the existing worker
// while it already owns the actual mixer lock. No sample or asset access.
#ifndef DUKEMP_XBOX_AUDIO_CACHE_SPLIT_H
#define DUKEMP_XBOX_AUDIO_CACHE_SPLIT_H
#include <stdint.h>
struct port_xbox_audio_cache_split_t {
    uint32_t magic[4],version,size,sequence,snapshots,valid,accounted,kept,
        decoded_only,eligible,referenced,encoded_copy_bytes,private_ring_bytes,
        shared_sound_count,decoded_only_count,eligible_count,referenced_count,
        voice_count,shared_voice_count,playing_shared,ring_voice_count,
        playing_ring,allocated_ring_count,ref_under_stream_bytes,ref_under_count,
        largest_ref,largest_eligible,invalid,overflow;
};
static_assert(sizeof(port_xbox_audio_cache_split_t)==128,"cache split receipt layout");
extern "C" volatile port_xbox_audio_cache_split_t duke_xbox_audio_cache_split_receipt;
#endif
