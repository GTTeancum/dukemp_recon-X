// Optional aggregate source sound-cache lifetime metadata. No sample/data access.
#include <stdint.h>
#include <stddef.h>
#include "xbox_memory.h"
extern "C" int port_xbox_sound_encoded_bytes(const port_sound_t*,uint32_t*);
struct port_xbox_source_sound_cache_t {
    uint32_t magic[4],version,size,sequence,status,samples,calls,total_pages,available_pages,
      tracked,items,encoded_items,encoded_bytes,unref_items,unref_bytes,
      eligible_items,eligible_bytes,referenced_items,referenced_bytes,
      excluded_unref_items,excluded_unref_bytes,zero_encoded,reason,ticker,slabs;
};
_Static_assert(sizeof(port_xbox_source_sound_cache_t)==112,"source sound cache receipt");
extern "C" { __attribute__((aligned(16))) volatile port_xbox_source_sound_cache_t duke_xbox_source_sound_cache_receipt={
    {0x454b5544,0x43435341,0x314c4758,0x54504352},1,sizeof(port_xbox_source_sound_cache_t)
}; }
_Static_assert(sizeof(sound_item_t)==4&&sizeof(c_item_t)==152&&offsetof(c_item_t,name)==88&&memory_manager::SECLEVEL_AR_SIZE==256,"source sound cache ABI");
static memory_manager *ssc_manager;
static unsigned ssc_tracked,ssc_bad,ssc_calls,ssc_samples,ssc_seq,ssc_last_band=0xffffffffu;
static void ssc_load(c_item_t *item) {
    if(!item||!item->manager||ssc_tracked>=4096u||(ssc_tracked&&ssc_manager!=item->manager)){ssc_bad=1;return;}
    if(!ssc_tracked)ssc_manager=item->manager;
    ++ssc_tracked;
}
static void ssc_free(c_item_t *item) {
    if(!item||!ssc_tracked||ssc_manager!=item->manager){ssc_bad=1;return;}
    if(!--ssc_tracked)ssc_manager=0;
}
static void ssc_reopen() {
    // Existing close destroys worker owners before source CI_MEM cleanup.
    // Never query stale prior-device owners if any source entries survived.
    if(ssc_tracked||ssc_manager)ssc_bad=1;
    ssc_last_band=0xffffffffu;
}
static bool ssc_add(uint32_t &v,uint32_t n) {
    if(n>64u*1024u*1024u-v)return false;
    v+=n;return true;
}
static unsigned ssc_scan(port_xbox_source_sound_cache_t &r) {
    if(ssc_bad)return 1;
    if(!ssc_tracked)return ssc_manager?2u:0u;
    if(!ssc_manager)return 2;
    memory_manager &m=*ssc_manager;
    c_item_ops *ops=snd_sys_get_sound_ops();
    if(!ops||!ops->load||!ops->free||m.num_citas>4096u||(m.num_citas&&!m.citems))return 3;
    r.ticker=m.ticker;r.slabs=m.num_citas;
    for(unsigned n=0;n<m.num_citas;++n) {
        c_item_t *base=m.citems[n];if(!base)return 4;
        const bool anon=(base->flags&0x80u)!=0;
        const unsigned stride=anon?offsetof(c_item_t,name):sizeof(c_item_t);
        for(unsigned k=0;k<256u;++k) {
            c_item_t *i=(c_item_t*)((char*)base+k*stride);
            if(i->manager!=&m||i->index!=((n<<8)+k)||((i->flags&0x80u)!=0)!=anon)return 5;
            if((i->flags&0x48u)!=0x48u||i->ci_ops!=ops)continue;
            if(anon||i->size!=sizeof(sound_item_t)||!i->mem_data||r.items>=ssc_tracked)return 6;
            const sound_item_t *d=(const sound_item_t*)i->mem_data;
            uint32_t bytes=0;
            if(!port_xbox_sound_encoded_bytes(d->sound,&bytes))return 7;
            ++r.items;
            if(bytes){++r.encoded_items;if(!ssc_add(r.encoded_bytes,bytes))return 8;}
            else ++r.zero_encoded;
            if(i->refs) {
                ++r.referenced_items;if(!ssc_add(r.referenced_bytes,bytes))return 8;
                continue;
            }
            ++r.unref_items;if(!ssc_add(r.unref_bytes,bytes))return 8;
            // Exact currently loaded, ordinary named MLRU owner; no source
            // reference/fix/lock/hardware/dependency or current-frame use.
            const bool eligible=i->flags==0x49u&&!i->fixed&&!i->locked&&!i->hw_refs&&!i->hw_data&&
               !i->parent&&!i->first_child&&!i->im_data&&!i->user_p&&i->atime!=m.ticker;
            if(eligible){++r.eligible_items;if(!ssc_add(r.eligible_bytes,bytes))return 8;}
            else {++r.excluded_unref_items;if(!ssc_add(r.excluded_unref_bytes,bytes))return 8;}
        }
    }
    if(r.items!=ssc_tracked||r.items!=r.referenced_items+r.unref_items||
       r.unref_items!=r.eligible_items+r.excluded_unref_items||
       r.encoded_bytes!=r.referenced_bytes+r.unref_bytes||
       r.unref_bytes!=r.eligible_bytes+r.excluded_unref_bytes||
       r.items!=r.encoded_items+r.zero_encoded)return 9;
    return 0;
}
static void ssc_sample() {
    ++ssc_calls;
    if(ssc_last_band!=0xffffffffu&&(ssc_calls&7u))return;
    port_xbox_memory_t mem;
    if(!port_xbox_memory_info(&mem)||mem.page_bytes!=4096u||!mem.total_pages||mem.available_pages>mem.total_pages)return;
    unsigned band=mem.available_pages>=2048u?4u:mem.available_pages>=1024u?3u:mem.available_pages>=512u?2u:mem.available_pages>=128u?1u:0u;
    if(ssc_last_band!=0xffffffffu&&band>=ssc_last_band&&(ssc_calls&127u))return;
    ssc_last_band=band;
    port_xbox_source_sound_cache_t r={};r.calls=ssc_calls;r.samples=++ssc_samples;
    r.total_pages=mem.total_pages;r.available_pages=mem.available_pages;r.tracked=ssc_tracked;
    r.reason=ssc_scan(r);r.status=r.reason?2u:1u;
    __atomic_store_n(&duke_xbox_source_sound_cache_receipt.sequence,++ssc_seq,__ATOMIC_SEQ_CST);
    const unsigned char *src=(const unsigned char*)&r+7u*sizeof(uint32_t);
    volatile unsigned char *dst=(volatile unsigned char*)&duke_xbox_source_sound_cache_receipt+7u*sizeof(uint32_t);
    for(unsigned j=0;j<sizeof(r)-7u*sizeof(uint32_t);++j)dst[j]=src[j];
    __atomic_store_n(&duke_xbox_source_sound_cache_receipt.sequence,++ssc_seq,__ATOMIC_RELEASE);
}

#if defined(DUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM) && DUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM
#include "xbox_source_sound_reclaim.inc"
#endif
