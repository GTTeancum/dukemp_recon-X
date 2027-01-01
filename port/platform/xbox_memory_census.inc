// Optional aggregate-only observations through public, real owners:
// exact pinned dlmalloc mallinfo ABI and Xbox kernel MM_STATISTICS.
// No heap pointer traversal here, allocations, trim, or game state changes.
struct port_dlmallinfo_t {
    size_t arena,ordblks,smblks,hblks,hblkhd,usmblks,fsmblks,uordblks,fordblks,keepcost;
};
static_assert(sizeof(port_dlmallinfo_t)==40,"pinned native dlmallinfo ABI");
extern "C" port_dlmallinfo_t dlmallinfo(void);
extern "C" size_t dlmalloc_footprint(void);
struct xbox_memory_census_t {
    uint32_t magic[4],version,size,sequence,status,samples,presents,
        total,available,vm_committed,vm_reserved,cache_pages,pool_pages,stack_pages,image_pages,
        arena,free_chunks,mmapped,max_footprint,used,free_bytes,top_bytes,footprint_before,
        footprint_after,available_after,valid_heap;
};
static_assert(sizeof(xbox_memory_census_t)==116,"memory census ABI");
extern "C" {alignas(16) volatile xbox_memory_census_t duke_xbox_memory_census_receipt={
    {0x454b5544,0x534e434d,0x314c4758,0x54504352},1,sizeof(xbox_memory_census_t)
};}
static unsigned census_last_present=UINT32_MAX,census_last_band=UINT32_MAX;
#if defined(DUKEMP_XBOX_MEMORY_CENSUS_LOW512) && DUKEMP_XBOX_MEMORY_CENSUS_LOW512
// One extra bounded attempted census on the first completed present under
// severe pressure, per process. Mode-open/close force calls do not consume it.
static bool census_low512_attempted;
#endif
static void sample_memory_census(unsigned frame,bool force) {
    MM_STATISTICS first={};first.Length=sizeof(first);
    if(!NT_SUCCESS(MmQueryStatistics(&first))||!first.TotalPhysicalPages||
       first.AvailablePages>first.TotalPhysicalPages)return;
    // The allocator's actual mallinfo owns its lock and walks its own
    // chunks. Sample sparsely and at genuine pressure-band crossings.
    unsigned band=first.AvailablePages>=2048?4u:first.AvailablePages>=1024?3u:
        first.AvailablePages>=512?2u:first.AvailablePages>=128?1u:0u;
#if defined(DUKEMP_XBOX_MEMORY_CENSUS_LOW512) && DUKEMP_XBOX_MEMORY_CENSUS_LOW512
    // Existing checked first sample; no extra kernel query or retry. A real
    // post-present call is the only unforced caller. Claim before mallinfo:
    // even a failed trailing statistics query cannot repeat the extra walk.
    const bool first_low=!force&&!census_low512_attempted&&first.AvailablePages<=512u;
    if(first_low)census_low512_attempted=true;
    const bool ordinary_skip=!force&&census_last_present!=UINT32_MAX&&frame-census_last_present<120u&&
       (band>=census_last_band||frame-census_last_present<8u);
    if(ordinary_skip&&!first_low)return;
    // An extra sample must not move the ordinary cadence markers.
    if(!ordinary_skip){census_last_present=frame;census_last_band=band;}
#else
    if(!force&&census_last_present!=UINT32_MAX&&frame-census_last_present<120u&&
       (band>=census_last_band||frame-census_last_present<8u))return;
    census_last_present=frame;census_last_band=band;
#endif
    const auto before=dlmalloc_footprint();const auto h=dlmallinfo();const auto after=dlmalloc_footprint();
    MM_STATISTICS last={};last.Length=sizeof(last);
    if(!NT_SUCCESS(MmQueryStatistics(&last))||last.TotalPhysicalPages!=first.TotalPhysicalPages||
       last.AvailablePages>last.TotalPhysicalPages)return;
    // The worker may allocate between these independent supported queries.
    // Preserve both endpoints and mark heap data valid only at consistent
    // footprint. Do not infer non-CRT pages by subtracting overlapping fields.
    const uint64_t owned=(uint64_t)h.arena+h.hblkhd,accounted=(uint64_t)h.uordblks+h.fordblks;
    auto&r=duke_xbox_memory_census_receipt;
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    r.status=1;++r.samples;r.presents=frame;r.total=first.TotalPhysicalPages;r.available=first.AvailablePages;
    r.vm_committed=first.VirtualMemoryBytesCommitted;r.vm_reserved=first.VirtualMemoryBytesReserved;
    r.cache_pages=first.CachePagesCommitted;r.pool_pages=first.PoolPagesCommitted;
    r.stack_pages=first.StackPagesCommitted;r.image_pages=first.ImagePagesCommitted;
    r.arena=h.arena;r.free_chunks=h.ordblks;r.mmapped=h.hblkhd;r.max_footprint=h.usmblks;
    r.used=h.uordblks;r.free_bytes=h.fordblks;r.top_bytes=h.keepcost;
    r.footprint_before=before;r.footprint_after=after;r.available_after=last.AvailablePages;
    r.valid_heap=before==after&&owned==before&&accounted==before&&h.usmblks>=before;
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
}
