// Optional compiled-shader CPU allocation accounting; no shader instructions or pixels read.
#include <stdint.h>
#include <stddef.h>
#include "xbox_memory.h"
size_t port_block_size(void*);
struct shader_cache_measure_t {
    uint32_t magic[4],version,size,sequence,status,reason,calls,samples,total_pages,free_pages,
      live,allocs,frees,requested,usable,peak_requested,peak_usable,observed,observed_requested,
      observed_usable,strict_count,strict_requested,strict_usable,referenced_count,referenced_usable,ticker,slabs;
};
_Static_assert(sizeof(shader_cache_measure_t)==120,"compiled shader CPU receipt");
_Static_assert(sizeof(cshader_t)==28&&sizeof(cspass_t)==200&&sizeof(sinst_t)==44&&
    sizeof(c_item_t)==152&&offsetof(c_item_t,name)==88&&memory_manager::SECLEVEL_AR_SIZE==256,"compiled shader ABI");
extern "C" {__attribute__((aligned(16))) volatile shader_cache_measure_t duke_xbox_shader_cache_receipt={
    {0x454b5544,0x43444853,0x314c4758,0x54504352},1,sizeof(shader_cache_measure_t)
};}
static uint32_t sc_seq,sc_calls,sc_samples,sc_live,sc_allocs,sc_frees,sc_req,sc_usable,sc_peak_req,sc_peak_usable,sc_bad;
static uint32_t sc_last_band=0xffffffffu;
static memory_manager *sc_manager;static const c_item_ops *sc_ops;static const void *sc_tag;
struct sc_extent{uint32_t requested,usable;memory_manager *manager;bool valid;};
static bool sc_callback(const c_item_t *i){
    return i&&i->ci_ops&&i->ci_ops->hw_type==0&&
      i->ci_ops->hw_load==rend_hw_shd_load&&i->ci_ops->hw_free==rend_hw_shd_free;
}
// Only known live exact shader allocation bases. The pass pointer marks the
// originally reserved code area even if the final environment-op sizes shrink.
static bool sc_layout(const c_item_t *i,sc_extent &out){
    if(!sc_callback(i)||!(i->flags&4u)||!i->hw_data||!i->manager)return false;
    cshader_t *s=(cshader_t*)i->hw_data;
    const size_t usable=port_block_size(s);
    if(usable<sizeof(cshader_t)||usable>64u*1024u*1024u)return false;
    const uintptr_t a=(uintptr_t)s,b=(uintptr_t)s->pass;
    if(b<a||b-a<sizeof(cshader_t)||b-a>usable||s->pass_count>8u)return false;
    const uint32_t code=(uint32_t)(b-a)-sizeof(cshader_t);
    if(code%sizeof(sinst_t)||code>(8u*12u*16u*sizeof(sinst_t)))return false;
    const uint32_t pass=s->pass_count*sizeof(cspass_t);
    if(pass>usable-(b-a))return false;
    out.requested=(uint32_t)(b-a)+pass;out.usable=(uint32_t)usable;out.manager=i->manager;out.valid=true;
    return true;
}
static void sc_loaded(c_item_t *i,uint32_t requested){
    sc_extent e={};
    if(sc_bad)return;
    if(!sc_layout(i,e)||e.requested!=requested||!i->user_p||
       (sc_live&&(sc_manager!=e.manager||sc_ops!=i->ci_ops||sc_tag!=i->user_p))||
       sc_live>=4096u||sc_allocs==0xffffffffu||e.requested>64u*1024u*1024u-sc_req||
       e.usable>64u*1024u*1024u-sc_usable){sc_bad=1;return;}
    if(!sc_live){sc_manager=e.manager;sc_ops=i->ci_ops;sc_tag=i->user_p;}
    ++sc_live;++sc_allocs;sc_req+=e.requested;sc_usable+=e.usable;
    if(sc_req>sc_peak_req)sc_peak_req=sc_req;
    if(sc_usable>sc_peak_usable)sc_peak_usable=sc_usable;
}
static sc_extent sc_prepare_free(c_item_t *i){
    sc_extent e={};
    if(!sc_bad&&(!sc_live||!sc_layout(i,e)||e.manager!=sc_manager||i->ci_ops!=sc_ops||i->user_p!=sc_tag)){
        sc_bad=1;e.valid=false;
    }
    return e;
}
static void sc_freed(const sc_extent &e){
    if(sc_bad)return;
    if(!e.valid||!sc_live||e.manager!=sc_manager||sc_frees==0xffffffffu||e.requested>sc_req||e.usable>sc_usable){sc_bad=2;return;}
    --sc_live;++sc_frees;sc_req-=e.requested;sc_usable-=e.usable;
    if(!sc_live){
        if(sc_req||sc_usable){sc_bad=2;return;}
        sc_manager=0;sc_ops=0;sc_tag=0;
    }
}
static bool sc_add(uint32_t &v,uint32_t n){if(n>64u*1024u*1024u-v)return false;v+=n;return true;}
static unsigned sc_scan(shader_cache_measure_t &r){
    if(sc_bad)return sc_bad;
    if(!sc_live)return sc_manager||sc_ops||sc_tag||sc_req||sc_usable?3u:0u;
    if(!sc_manager||!sc_ops||!sc_tag)return 3;
    memory_manager &m=*sc_manager;r.ticker=m.ticker;r.slabs=m.num_citas;
    if(m.num_citas>4096u||(m.num_citas&&!m.citems))return 4;
    for(unsigned n=0;n<m.num_citas;++n){
        c_item_t *base=m.citems[n];if(!base)return 4;
        const bool anon=(base->flags&0x80u)!=0;
        const unsigned stride=anon?offsetof(c_item_t,name):sizeof(c_item_t);
        for(unsigned k=0;k<256u;++k){
            c_item_t *i=(c_item_t*)((char*)base+k*stride);
            if(i->manager!=&m||i->index!=((n<<8)+k)||((i->flags&0x80u)!=0)!=anon)return 5;
            if((i->flags&0x44u)!=0x44u||!sc_callback(i))continue;
            sc_extent e={};
            if(anon||i->ci_ops!=sc_ops||i->user_p!=sc_tag||r.observed>=sc_live||!sc_layout(i,e))return 6;
            ++r.observed;if(!sc_add(r.observed_requested,e.requested)||!sc_add(r.observed_usable,e.usable))return 7;
            if(i->refs||i->hw_refs){++r.referenced_count;if(!sc_add(r.referenced_usable,e.usable))return 7;}
            // Known loader tag is non-null and exact identity; never inspect it.
            const bool strict=i->flags==0x14du&&!i->refs&&!i->hw_refs&&!i->fixed&&!i->locked&&
                !i->parent&&!i->first_child&&!i->im_data&&i->mem_data&&i->size&&
                i->ci_ops->load&&i->ci_ops->free&&i->atime!=m.ticker;
            if(strict){++r.strict_count;if(!sc_add(r.strict_requested,e.requested)||!sc_add(r.strict_usable,e.usable))return 7;}
        }
    }
    return r.observed==sc_live&&r.observed_requested==sc_req&&r.observed_usable==sc_usable?0u:8u;
}
static void sc_sample(){
    ++sc_calls;if(sc_last_band!=0xffffffffu&&(sc_calls&7u))return;
    port_xbox_memory_t p;
    if(!port_xbox_memory_info(&p)||p.page_bytes!=4096u||!p.total_pages||p.available_pages>p.total_pages)return;
    const unsigned band=p.available_pages>=2048u?4u:p.available_pages>=1024u?3u:p.available_pages>=512u?2u:p.available_pages>=128u?1u:0u;
    if(sc_last_band!=0xffffffffu&&band>=sc_last_band&&(sc_calls&127u))return;
    sc_last_band=band;shader_cache_measure_t r={};r.calls=sc_calls;r.samples=++sc_samples;
    r.total_pages=p.total_pages;r.free_pages=p.available_pages;r.live=sc_live;r.allocs=sc_allocs;r.frees=sc_frees;
    r.requested=sc_req;r.usable=sc_usable;r.peak_requested=sc_peak_req;r.peak_usable=sc_peak_usable;
    r.reason=sc_scan(r);r.status=r.reason?2u:1u;
    __atomic_store_n(&duke_xbox_shader_cache_receipt.sequence,++sc_seq,__ATOMIC_SEQ_CST);
    const unsigned char *src=(const unsigned char*)&r+7*sizeof(uint32_t);
    volatile unsigned char *dst=(volatile unsigned char*)&duke_xbox_shader_cache_receipt+7*sizeof(uint32_t);
    for(unsigned j=0;j<sizeof(r)-7*sizeof(uint32_t);++j)dst[j]=src[j];
    __atomic_store_n(&duke_xbox_shader_cache_receipt.sequence,++sc_seq,__ATOMIC_RELEASE);
}
