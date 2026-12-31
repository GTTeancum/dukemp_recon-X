// Optional native metadata only. Called by the actual source worker under
// its existing mixer lock. No sound names, encoded bytes or PCM are read.
struct port_xbox_audio_stream_sources_t {
    uint32_t magic[4],version,size,sequence,snapshots,valid,invalid,overflow,threshold,ring_frames,
        accepted[3],live[3],shared[3],rings[3],playing[3],ring_bytes[3],
        owner_count[5],decoded_bytes[5],encoded_bytes[5],
        candidate_count,candidate_decoded,candidate_ring,candidate_max,
        threshold_count[3],threshold_saving[3];
};
static_assert(sizeof(port_xbox_audio_stream_sources_t)==224,"stream source receipt ABI");
extern "C" {alignas(16) volatile port_xbox_audio_stream_sources_t duke_xbox_audio_stream_sources_receipt={
    {0x454b5544,0x4d525453,0x314c4758,0x54504352},1,sizeof(port_xbox_audio_stream_sources_t)
};}
static uint64_t stream_source_accepted[3],stream_source_epoch;
static uint32_t stream_source_bad;
static void stream_source_accept(const port_voice_t*v){
    ++stream_source_epoch;
    if(v->source_request_kind<1u||v->source_request_kind>3u){++stream_source_bad;return;}
    ++stream_source_accepted[v->source_request_kind-1u];
}
// Worker owns all counters. Drop never mutates audio decisions.
static void stream_source_retire(){++stream_source_epoch;}
static void observe_audio_stream_sources(bool force){
    static int last_kept=-1;
    static uint64_t last_epoch=UINT64_MAX;
    if(!force&&last_kept==kept&&last_epoch==stream_source_epoch)return;
    last_kept=kept;last_epoch=stream_source_epoch;
    constexpr unsigned voice_max=512,sound_max=4096;
    static const uint32_t candidate_threshold[3]={256u<<10,512u<<10,1u<<20};
    uint32_t live[3]={},shared[3]={},rings[3]={},playing[3]={},owners[5]={},nc[3]={};
    uint64_t ring_bytes[3]={},decoded_bytes[5]={},encoded_bytes[5]={},saving[3]={};
    uint64_t candidate_decoded=0,candidate_ring=0,candidate_max=0,accounted=0;
    uint32_t candidate_count=0,invalid=stream_source_bad,overflow=0,nv=0,ns=0,matched_total=0;
    for(port_voice_t*v=voices;v;v=v->next){
        if(++nv>voice_max){++invalid;break;}
        unsigned k=v->source_request_kind;
        if(!v->sound||k<1||k>3){++invalid;continue;}
        --k;++live[k];if(v->playing)++playing[k];
        if(v->from==&v->own){
            ++rings[k];
            if(v->own.data)ring_bytes[k]+=split_bytes(v->own.room,v->sound->channels,invalid);
        }else if(v->from==&v->sound->all)++shared[k];
        else ++invalid;
    }
    if(nv<=voice_max)for(port_sound_t*s=sounds;s;s=s->next){
        if(++ns>sound_max){++invalid;break;}
        unsigned mask=0,matched=0;
        port_voice_t*only=nullptr;
        if(s->voices){
            unsigned walked=0;
            for(port_voice_t*v=voices;v;v=v->next){
                if(++walked>voice_max){++invalid;break;}
                if(v->sound!=s)continue;
                ++matched;only=v;
                unsigned k=v->source_request_kind;
                if(k<1||k>3){++invalid;continue;}
                mask|=1u<<(k-1);
            }
        }
        if(s->voices<0||(unsigned)s->voices!=matched)++invalid;
        matched_total+=matched;
        unsigned k=mask==0?0u:mask==1?1u:mask==2?2u:mask==4?3u:4u;
        ++owners[k];
        uint64_t bytes=0;
        if(s->all.data){
            bytes=split_bytes(s->frames,s->channels,invalid);
            decoded_bytes[k]+=bytes;accounted+=bytes;
        }
        if(s->file){
            if(s->size>0)encoded_bytes[k]+=(unsigned)s->size;
            else ++invalid;
        }
        // Only an encoded, actually sole, shared loop-stream request can
        // conservatively be compared to one existing private ring. Never
        // infer a shared effect or mixed owner is eligible.
        if(k==3&&matched==1&&only&&only->from==&s->all&&s->file&&s->all.data){
            uint64_t ring=split_bytes(AHEAD*2,s->channels,invalid);
            if(bytes>(unsigned)LONG_STREAM){++invalid;continue;}
            if(bytes>ring){
                ++candidate_count;candidate_decoded+=bytes;candidate_ring+=ring;
                if(bytes>candidate_max)candidate_max=bytes;
                for(unsigned i=0;i<3;++i)if(bytes>candidate_threshold[i]){
                    ++nc[i];saving[i]+=bytes-ring;
                }
            }
        }
    }
    if(matched_total!=nv||kept<0||accounted!=(uint32_t)kept)++invalid;
    volatile auto&r=duke_xbox_audio_stream_sources_receipt;
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    ++r.snapshots;r.threshold=LONG_STREAM;r.ring_frames=AHEAD*2;
    for(unsigned i=0;i<3;++i){
        r.accepted[i]=split_checked(stream_source_accepted[i],overflow);
        r.live[i]=live[i];r.shared[i]=shared[i];r.rings[i]=rings[i];r.playing[i]=playing[i];
        r.ring_bytes[i]=split_checked(ring_bytes[i],overflow);
        r.threshold_count[i]=nc[i];r.threshold_saving[i]=split_checked(saving[i],overflow);
    }
    for(unsigned i=0;i<5;++i){
        r.owner_count[i]=owners[i];r.decoded_bytes[i]=split_checked(decoded_bytes[i],overflow);
        r.encoded_bytes[i]=split_checked(encoded_bytes[i],overflow);
    }
    r.candidate_count=candidate_count;r.candidate_decoded=split_checked(candidate_decoded,overflow);
    r.candidate_ring=split_checked(candidate_ring,overflow);r.candidate_max=split_checked(candidate_max,overflow);
    r.invalid=invalid;r.overflow=overflow;r.valid=!invalid&&!overflow;
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
}
