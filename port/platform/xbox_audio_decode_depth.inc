// Optional worker-owned numeric metadata; never read audio bytes.
// Shared buffers keep their original full logical allocation. This measures
// the source's published decoded prefix, not heap usable or physical pages.
struct port_xbox_audio_decode_depth_t {
    uint32_t magic[4],version,size,sequence,snapshots,valid,invalid,overflow,
        logical,decoded_only,encoded_full,encoded_prefix,encoded_count,partial_count,
        referenced_full,referenced_prefix,referenced_count,partial_referenced,
        vm_candidate_count,vm_full_pages,vm_prefix_pages_with_metadata,vm_potential_pages,
        largest_potential_pages;
};
static_assert(sizeof(port_xbox_audio_decode_depth_t)==104,"decode depth receipt ABI");
extern "C" {alignas(16) volatile port_xbox_audio_decode_depth_t duke_xbox_audio_decode_depth_receipt={
    {0x454b5544,0x48545044,0x314c4758,0x54504352},1,sizeof(port_xbox_audio_decode_depth_t)
};}
static uint64_t depth_pages(uint64_t bytes){return bytes/4096u+(bytes%4096u!=0);}
static void observe_audio_decode_depth(bool force){
    uint64_t logical=0,wav=0,full=0,prefix=0,reffull=0,refprefix=0,fullpages=0,prefixpages=0,possible=0,largest=0;
    uint32_t count=0,partial=0,refs=0,partialref=0,candidates=0,invalid=0,overflow=0,walked=0;
    for(port_sound_t*s=sounds;s;s=s->next){
        if(++walked>4096u){++invalid;break;}
        if(!s->all.data)continue;
        const auto capacity=split_bytes(s->frames,s->channels,invalid);
        logical+=capacity;
        if(!s->file){wav+=capacity;continue;}
        if(s->all.room!=s->frames||s->all.start!=0||s->all.count<0||s->all.count>s->frames||s->voices<0){
            ++invalid;continue;
        }
        const auto used=split_bytes((int)s->all.count,s->channels,invalid);
        ++count;full+=capacity;prefix+=used;
        if(used<capacity)++partial;
        if(s->voices>0){++refs;reffull+=capacity;refprefix+=used;if(used<capacity)++partialref;}
        // Same logical extent: only prefix pages and one hypothetical metadata
        // page would be committed. This is arithmetic, not an allocation.
        const auto f=depth_pages(capacity),p=depth_pages(used)+1u;
        if(capacity>=65536u&&f>p){
            ++candidates;fullpages+=f;prefixpages+=p;possible+=f-p;
            if(f-p>largest)largest=f-p;
        }
    }
    if(kept<0||logical!=(uint32_t)kept||logical!=wav+full)++invalid;
    static uint64_t old_logical=UINT64_MAX,old_prefix=UINT64_MAX,old_possible=UINT64_MAX,old_refprefix=UINT64_MAX;
    static uint32_t old_count=UINT32_MAX,old_refs=UINT32_MAX,old_invalid=UINT32_MAX;
    if(!force&&logical==old_logical&&prefix==old_prefix&&possible==old_possible&&refprefix==old_refprefix&&
       count==old_count&&refs==old_refs&&invalid==old_invalid)return;
    old_logical=logical;old_prefix=prefix;old_possible=possible;old_refprefix=refprefix;
    old_count=count;old_refs=refs;old_invalid=invalid;
    auto&r=duke_xbox_audio_decode_depth_receipt;
    const auto seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    ++r.snapshots;r.logical=split_checked(logical,overflow);r.decoded_only=split_checked(wav,overflow);
    r.encoded_full=split_checked(full,overflow);r.encoded_prefix=split_checked(prefix,overflow);
    r.encoded_count=count;r.partial_count=partial;
    r.referenced_full=split_checked(reffull,overflow);r.referenced_prefix=split_checked(refprefix,overflow);
    r.referenced_count=refs;r.partial_referenced=partialref;
    r.vm_candidate_count=candidates;r.vm_full_pages=split_checked(fullpages,overflow);
    r.vm_prefix_pages_with_metadata=split_checked(prefixpages,overflow);r.vm_potential_pages=split_checked(possible,overflow);
    r.largest_potential_pages=split_checked(largest,overflow);
    r.invalid=invalid;r.overflow=overflow;r.valid=!invalid&&!overflow;
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
}
