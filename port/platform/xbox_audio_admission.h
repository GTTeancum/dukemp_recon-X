#ifndef DUKEMP_XBOX_AUDIO_ADMISSION_H
#define DUKEMP_XBOX_AUDIO_ADMISSION_H
#include <stdint.h>
// Terminal public application admission only. No samples, names, pointers,
// decoder state, allocation sizes, or reasons internal to format admission.
enum port_xbox_audio_admission_reason_t : uint32_t {
    AUDIO_ADMISSION_BAD_ARGUMENT=1,
    AUDIO_ADMISSION_NO_DEVICE=2,
    AUDIO_ADMISSION_SOUND_OWNER_ALLOCATION_FAILED=3,
    AUDIO_ADMISSION_FILE_COPY_ALLOCATION_FAILED=4,
    AUDIO_ADMISSION_OTHER_REJECTED=5,
    AUDIO_ADMISSION_SOUND_QUEUED=6
};
struct port_xbox_audio_admission_receipt_t {
    uint32_t magic[4],version,size,sequence,owner_tid,returns,omitted;
    uint32_t counts[6],last_status,last_failure,last_failure_return;
};
static_assert(sizeof(port_xbox_audio_admission_receipt_t)==76,"admission receipt ABI");
extern "C" volatile port_xbox_audio_admission_receipt_t duke_xbox_audio_admission_receipt;
// Sole terminal producer identity. A sticky omitted flag invalidates the
// complete census if another caller or a counter boundary is observed.
// Never wait for a receipt writer or affect the underlying application result.
inline void port_xbox_audio_admission_record(volatile port_xbox_audio_admission_receipt_t&r,
        uint32_t tid,uint32_t reason) {
    if(!tid||reason<AUDIO_ADMISSION_BAD_ARGUMENT||reason>AUDIO_ADMISSION_SOUND_QUEUED) {
        __atomic_store_n(&r.omitted,1u,__ATOMIC_RELEASE);return;
    }
    uint32_t owner=__atomic_load_n(&r.owner_tid,__ATOMIC_ACQUIRE);
    if(!owner) {
        uint32_t zero=0;
        __atomic_compare_exchange_n(&r.owner_tid,&zero,tid,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
        owner=__atomic_load_n(&r.owner_tid,__ATOMIC_ACQUIRE);
    }
    if(owner!=tid) {
        __atomic_store_n(&r.omitted,1u,__ATOMIC_RELEASE);return;
    }
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    const uint32_t i=reason-1u;
    if((seq&1u)||seq>UINT32_MAX-2u||r.returns==UINT32_MAX||r.counts[i]==UINT32_MAX) {
        __atomic_store_n(&r.omitted,1u,__ATOMIC_RELEASE);return;
    }
    __atomic_store_n(&r.sequence,seq+1u,__ATOMIC_SEQ_CST);
    ++r.returns;++r.counts[i];r.last_status=reason;
    if(reason!=AUDIO_ADMISSION_SOUND_QUEUED) {
        r.last_failure=reason;r.last_failure_return=r.returns;
    }
    __atomic_store_n(&r.sequence,seq+2u,__ATOMIC_RELEASE);
}
#endif
