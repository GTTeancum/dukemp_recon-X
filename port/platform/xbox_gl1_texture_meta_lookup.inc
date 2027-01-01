// Optional ordinary compatibility metadata lookup; no texture/stage/GPU ownership change.
#if DUKEMP_XBOX_GL1_TEXTURE_META != 1 && DUKEMP_XBOX_GL1_TEXTURE_META != 2
#error "texture metadata mode: 1 shadow measurement, 2 direct cache"
#endif
struct meta_lookup_receipt_t {
    uint32_t magic[4],version,size,sequence,status,mode,lookups,hits,misses,
      scans,nodes,created,retired,invalidated,entries,mismatch,overflow,observations;
};
static_assert(sizeof(meta_lookup_receipt_t)==84,"texture metadata lookup receipt");
extern "C" {alignas(16) volatile meta_lookup_receipt_t duke_xbox_texture_lookup_receipt={
    {0x454b5544,0x4b4f4f4c,0x314c4758,0x54504352},1,sizeof(meta_lookup_receipt_t)
};}
struct meta_entry { GLuint name;texture_t *value; };
static meta_entry meta_entries[16];
static uint32_t meta_seq,meta_lookups,meta_hits,meta_misses,meta_scans,meta_nodes,
 meta_created,meta_retired,meta_invalidated,meta_mismatch,meta_overflow,meta_observations;
static void meta_add(uint32_t &v,uint32_t n=1u) {
    if(n>UINT32_MAX-v){meta_overflow=1;return;}
    v+=n;
}
static void meta_published(bool force) {
    if(!force&&meta_lookups!=1u&&(meta_lookups&127u))return;
    meta_add(meta_observations);
    uint32_t entries=0;
    for(unsigned j=0;j<16u;++j)if(meta_entries[j].value)++entries;
    volatile auto&r=duke_xbox_texture_lookup_receipt;
    __atomic_store_n(&r.sequence,++meta_seq,__ATOMIC_SEQ_CST);
    r.status=meta_mismatch||meta_overflow?2u:1u;r.mode=DUKEMP_XBOX_GL1_TEXTURE_META;
    r.lookups=meta_lookups;r.hits=meta_hits;r.misses=meta_misses;r.scans=meta_scans;r.nodes=meta_nodes;
    r.created=meta_created;r.retired=meta_retired;r.invalidated=meta_invalidated;r.entries=entries;
    r.mismatch=meta_mismatch;r.overflow=meta_overflow;r.observations=meta_observations;
    __atomic_store_n(&r.sequence,++meta_seq,__ATOMIC_RELEASE);
}
static void meta_install(GLuint id,texture_t *t) {
    if(id&&t&&!meta_mismatch&&!meta_overflow)meta_entries[id&15u]={id,t};
}
static void meta_new(GLuint id,texture_t *t){
    meta_add(meta_created);meta_install(id,t);
}
static void meta_forget(GLuint id,texture_t *t){
    meta_add(meta_retired);
    // Every normal entry lives in precisely its own name slot. Fall back
    // safely if any unexpected alias is encountered; never retain freed t.
    for(unsigned j=0;j<16u;++j){
        meta_entry &e=meta_entries[j];
        if(e.value&&(e.name==id||e.value==t)){
            if(j!=(id&15u)||e.name!=id||e.value!=t)meta_add(meta_mismatch);
            e={};meta_add(meta_invalidated);
        }
    }
}
static void meta_close(){
    // The original list has already retired every record. No stale entry
    // may survive this ordinary context boundary.
    for(unsigned j=0;j<16u;++j) {
        if(meta_entries[j].value)meta_add(meta_mismatch);
        meta_entries[j]={};
    }
    if(meta_created!=meta_retired)meta_add(meta_mismatch);
    meta_published(true);
}
static texture_t *meta_find(GLuint id){
    meta_entry &e=meta_entries[id&15u];
    bool hit=id&&e.name==id&&e.value&&!meta_mismatch&&!meta_overflow;
    meta_add(meta_lookups);
#if DUKEMP_XBOX_GL1_TEXTURE_META == 2
    if(hit){meta_add(meta_hits);meta_published(false);return e.value;}
#endif
    texture_t *found=nullptr;
    uint32_t nodes=0;
    for(texture_t *t=textures;t;t=t->next) {
        ++nodes;
        if(t->name==id){found=t;break;}
    }
    meta_add(meta_scans);meta_add(meta_nodes,nodes);
    if(hit&&found!=e.value){
        // Shadow mode always returns the actual original list result.
        meta_add(meta_mismatch);e={};hit=false;
    }
    if(hit)meta_add(meta_hits);else meta_add(meta_misses);
    if(found)meta_install(id,found);
    meta_published(false);return found;
}
