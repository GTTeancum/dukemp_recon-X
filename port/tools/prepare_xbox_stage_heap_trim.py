#!/usr/bin/env python3
"""Generate exact optional ordinary stage allocation heap-trim candidate."""
import hashlib,pathlib,sys

# Public production or the exact previously linked R52 ordinary adapter.
PINS={"b3c383982c6203441394527f56c74d13a8498ca59239a4035e5b9acf95c623a2",
      "f6ffa0850805e3902f7c907dd44a6dbb9f208fb5af43054dc3c31fcbeaf4af4e"}
def once(s,a,b):
    if s.count(a)!=1:raise ValueError("unexpected source seam: "+a[:100])
    return s.replace(a,b,1)
def generate(s):
    if hashlib.sha256(s.encode()).hexdigest() not in PINS:raise ValueError("unexpected approved adapter")
    s=once(s,'#if defined(DUKEMP_XBOX_STAGE_SHARED_SLAB)\nextern "C" void *duke_pbgl_stage_borrow(uint32_t);',
'''#if defined(DUKEMP_XBOX_STAGE_HEAP_PRESSURE_TRIM)
#if !defined(DUKEMP_XBOX_STAGE_CAPACITY) || !defined(DUKEMP_XBOX_STAGE_PRESSURE) || !defined(DUKEMP_XBOX_STAGE_SHARED_SLAB) || !defined(DUKEMP_XBOX_HEAP_PRESSURE_TRIM)
#error "stage heap trim requires ordinary checked capacity, pressure, shared slab and heap owner"
#endif
#if (defined(DUKEMP_XBOX_STAGE_APPEND_EPOCH) && DUKEMP_XBOX_STAGE_APPEND_EPOCH) || (defined(DUKEMP_XBOX_STAGE_UV_DEDUP) && DUKEMP_XBOX_STAGE_UV_DEDUP)
#error "stage heap trim requires the independently qualified ordinary staging path"
#endif
#endif
#if defined(DUKEMP_XBOX_STAGE_SHARED_SLAB)
extern "C" void *duke_pbgl_stage_borrow(uint32_t);''')
    s=once(s,'void stage(unsigned first, unsigned count) {',
'''#if defined(DUKEMP_XBOX_STAGE_HEAP_PRESSURE_TRIM)
void trim_heap_for_new_stage(unsigned first,unsigned count,size_t bytes);
#endif
void stage(unsigned first, unsigned count) {''')
    s=once(s,'''            arena_borrowed=arena!=nullptr;
            if(!arena)
#endif
            arena=(unsigned char*)pbgl_alloc(bytes);
            r.free_after=port_xbox_gl1_free_pages();''',
'''            arena_borrowed=arena!=nullptr;
            if(!arena)
#endif
#if defined(DUKEMP_XBOX_STAGE_HEAP_PRESSURE_TRIM)
            {
                // Original check/fence and old stage retirement completed;
                // existing slab borrow did not return a live owner.
                trim_heap_for_new_stage(first,count,bytes);
                arena=(unsigned char*)pbgl_alloc(bytes);
            }
#else
            arena=(unsigned char*)pbgl_alloc(bytes);
#endif
            r.free_after=port_xbox_gl1_free_pages();''')
    s=once(s,'uint32_t heap_trim_sequence,heap_trim_attempts;\n',
'''uint32_t heap_trim_sequence,heap_trim_attempts;
#if defined(DUKEMP_XBOX_STAGE_HEAP_PRESSURE_TRIM)
struct heap_pressure_trim_t {
    uint32_t minimum_pages,footprint_before,footprint_after,free_before,free_after,result;
};
bool try_heap_pressure_trim(uint64_t bytes,bool dedicated,heap_pressure_trim_t &out) {
    if(!bytes||bytes>64u*1024u*1024u)return false;
    const uint32_t need=(uint32_t)((bytes+4095u)/4096u);
    uint32_t before=0,after=0;
    if((!dedicated&&need<2u)||!port_xbox_gl1_query_free_pages(before)||before>=need)return false;
    const size_t fp=dlmalloc_footprint();
    const int result=dlmalloc_trim(0);
    const size_t fp_after=dlmalloc_footprint();
    const bool observed=port_xbox_gl1_query_free_pages(after);
    out={need,(uint32_t)fp,(uint32_t)fp_after,before,observed?after:UINT32_MAX,(uint32_t)result};
    return true; // Attempted, not proof of page release or allocation success.
}
struct stage_heap_trim_receipt_t {
    uint32_t magic[4],version,size,sequence,attempts,first,count,request_bytes,minimum_pages,
             footprint_before,footprint_after,free_before,free_after,result;
};
static_assert(sizeof(stage_heap_trim_receipt_t)==68,"stage heap trim receipt ABI");
extern "C" {
alignas(16) volatile stage_heap_trim_receipt_t duke_xbox_stage_heap_trim_receipt={
    {0x454b5544,0x50485453,0x314c4758,0x54504352},1,sizeof(stage_heap_trim_receipt_t),0,0,0,0,0,0,0,0,0,0,0
};
}
uint32_t stage_heap_trim_sequence,stage_heap_trim_attempts;
void trim_heap_for_new_stage(unsigned first,unsigned count,size_t bytes) {
    // Dedicated allocator only after the existing completed fence, ordinary
    // old owner release and genuine failed slab borrow. No new retry path.
    if(arena||arena_size||arena_capacity||arena_borrowed||!count||count>65536u||first>65536u-count)return;
    heap_pressure_trim_t q={};
    if(!try_heap_pressure_trim(bytes,true,q))return;
    auto&r=duke_xbox_stage_heap_trim_receipt;
    __atomic_store_n(&r.sequence,++stage_heap_trim_sequence,__ATOMIC_SEQ_CST);
    r.attempts=++stage_heap_trim_attempts;
    r.first=first;r.count=count;r.request_bytes=(uint32_t)bytes;r.minimum_pages=q.minimum_pages;
    r.footprint_before=q.footprint_before;r.footprint_after=q.footprint_after;
    r.free_before=q.free_before;r.free_after=q.free_after;r.result=q.result;
    __atomic_store_n(&r.sequence,++stage_heap_trim_sequence,__ATOMIC_RELEASE);
}
#endif
''')
    old='''    if(level||t.internal||!bytes||bytes>64u*1024u*1024u)return;
    const uint32_t need=(uint32_t)((bytes+4095u)/4096u);
    uint32_t before=0,after=0;
    // Existing ordinary one-page requests can use already-backed slab slots.
    // Compressed owners are dedicated, so even a one-page deficit is real.
    if((!dedicated&&need<2u)||!port_xbox_gl1_query_free_pages(before)||before>=need)return;
    const size_t fp=dlmalloc_footprint();
    const int result=dlmalloc_trim(0); // public locked owner; no heap traversal by adapter.
    const size_t fp_after=dlmalloc_footprint();
    bool observed=port_xbox_gl1_query_free_pages(after);'''
    new='''    if(level||t.internal||!bytes||bytes>64u*1024u*1024u)return;
#if defined(DUKEMP_XBOX_STAGE_HEAP_PRESSURE_TRIM)
    // With the optional stage owner, share the identical checked trim rule.
    heap_pressure_trim_t q={};
    if(!try_heap_pressure_trim(bytes,dedicated,q))return;
    const uint32_t need=q.minimum_pages,before=q.free_before,after=q.free_after;
    const size_t fp=q.footprint_before,fp_after=q.footprint_after;
    const uint32_t result=q.result;
    const bool observed=after!=UINT32_MAX;
#else
'''+old.split('\n',1)[1]+'''
#endif'''
    return once(s,old,new)
if __name__=="__main__":
    if len(sys.argv)!=3:raise SystemExit("usage: prepare_xbox_stage_heap_trim.py APPROVED_COMPAT_CPP NEW_CPP")
    p,d=map(pathlib.Path,sys.argv[1:])
    s=generate(p.read_text())
    with d.open("x") as f:f.write(s)
