// Optional early, read-only eligibility census after ordinary nonstream precache return.
#if !defined(DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE) || !DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE
#error "precache census requires the existing exact source sound owner"
#endif
extern "C" unsigned long GetCurrentThreadId(void);
struct source_sound_precache_t {
    uint32_t magic[4],version,size,sequence,status,reason,calls,samples,total_pages,
      available_pages,thread,band,limit,tracked,items,encoded_items,encoded_bytes,
      unref_items,unref_bytes,eligible_items,eligible_bytes,referenced_items,referenced_bytes,
      excluded_unref_items,excluded_unref_bytes,zero_encoded,ticker,slabs,queries,invalid;
};
_Static_assert(sizeof(source_sound_precache_t)==132,"precache source receipt ABI");
extern "C" { __attribute__((aligned(16))) volatile source_sound_precache_t duke_xbox_source_sound_precache_receipt={
    {0x454b5544,0x43505341,0x314c4758,0x54504352},1,sizeof(source_sound_precache_t)
}; }
static const uint32_t spp_limit=2048u;
static uint32_t spp_owner,spp_calls,spp_samples,spp_queries,spp_seq,spp_done;
static uint32_t spp_band=0xffffffffu;
static void spp_bad(uint32_t reason) {
    __atomic_fetch_or(&duke_xbox_source_sound_precache_receipt.invalid,reason,__ATOMIC_RELEASE);
}
static bool spp_thread() {
    if(__atomic_load_n(&duke_xbox_source_sound_precache_receipt.invalid,__ATOMIC_ACQUIRE))return false;
    const uint32_t tid=(uint32_t)GetCurrentThreadId();
    uint32_t owner=__atomic_load_n(&spp_owner,__ATOMIC_ACQUIRE);
    if(!tid){spp_bad(1u);return false;}
    if(!owner){__atomic_compare_exchange_n(&spp_owner,&owner,tid,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
        owner=__atomic_load_n(&spp_owner,__ATOMIC_ACQUIRE);}
    if(owner!=tid){spp_bad(1u);return false;}
    return !__atomic_load_n(&duke_xbox_source_sound_precache_receipt.invalid,__ATOMIC_ACQUIRE);
}
static void spp_publish(const port_xbox_source_sound_cache_t &q,uint32_t status,uint32_t reason,
                        const port_xbox_memory_t &mem,uint32_t band) {
    volatile source_sound_precache_t &r=duke_xbox_source_sound_precache_receipt;
    __atomic_store_n(&r.sequence,++spp_seq,__ATOMIC_SEQ_CST);
    r.status=status;r.reason=reason;r.calls=spp_calls;r.samples=++spp_samples;
    r.total_pages=mem.total_pages;r.available_pages=mem.available_pages;
    r.thread=spp_owner;r.band=band;r.limit=spp_limit;
    r.tracked=q.tracked;r.items=q.items;r.encoded_items=q.encoded_items;r.encoded_bytes=q.encoded_bytes;
    r.unref_items=q.unref_items;r.unref_bytes=q.unref_bytes;
    r.eligible_items=q.eligible_items;r.eligible_bytes=q.eligible_bytes;
    r.referenced_items=q.referenced_items;r.referenced_bytes=q.referenced_bytes;
    r.excluded_unref_items=q.excluded_unref_items;r.excluded_unref_bytes=q.excluded_unref_bytes;
    r.zero_encoded=q.zero_encoded;r.ticker=q.ticker;r.slabs=q.slabs;r.queries=spp_queries;
    __atomic_store_n(&r.sequence,++spp_seq,__ATOMIC_RELEASE);
}
static void spp_sample() {
    if(__atomic_load_n(&spp_done,__ATOMIC_ACQUIRE)||!spp_thread()||spp_calls>=spp_limit)return;
    ++spp_calls;++spp_queries;
    port_xbox_memory_t mem={};port_xbox_source_sound_cache_t q={};
    if(!port_xbox_memory_info(&mem)||mem.total_pages!=16384u||mem.page_bytes!=4096u||
       mem.available_pages>mem.total_pages){
        spp_bad(2u);spp_publish(q,2u,100u,mem,0xffffffffu);return;
    }
    const uint32_t band=mem.available_pages>=2048u?4u:mem.available_pages>=1024u?3u:
       mem.available_pages>=512u?2u:mem.available_pages>=128u?1u:0u;
    // First observation, crossing down through a band, sparse periodic and bounded final.
    const uint32_t mask=band<=1u?15u:31u;
    if(band>=spp_band&&(spp_calls&mask)&&spp_calls!=spp_limit)return;
    if(band<spp_band)spp_band=band;
    q.tracked=ssc_tracked;
    const uint32_t reason=ssc_scan(q);
    if(reason)spp_bad(4u);
    spp_publish(q,reason?2u:spp_calls==spp_limit?3u:1u,reason,mem,band);
    if(spp_calls==spp_limit)__atomic_store_n(&spp_done,1u,__ATOMIC_RELEASE);
}
