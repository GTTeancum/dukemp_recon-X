// Xbox-only source-owned renderer cache policy; included at original frame boundary.
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_SOURCE_CACHE_MEASURE) && defined(DUKEMP_XBOX_SOURCE_CACHE_TOUCH)
#include "prism3d/core.h"
#include "xbox_source_texture_cache.h"
#include "xbox_pbgl_display.h"
#include <stddef.h>
#if defined(DUKEMP_XBOX_SOURCE_CACHE_MATH_O2)
#if !defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
#error Optimized source cache math requires the existing small-storage ABI.
#endif
typedef char cache_fast_caller_abi[(sizeof(port_xbox_cache_item)==64&&offsetof(port_xbox_cache_item,storage)==40&&sizeof(port_xbox_cache_totals)==832&&offsetof(port_xbox_cache_totals,storage_account)==592&&offsetof(port_xbox_cache_totals,cold_releasable)==824)?1:-1];
extern "C" bool duke_xbox_source_cache_add_optimized(port_xbox_cache_totals &,const port_xbox_cache_item &);
#endif
extern "C" uint32_t duke_pbgl_owner_physical(unsigned id);
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
extern "C" uint32_t duke_pbgl_owner_storage(unsigned id,uint32_t out[6]);
#endif
enum {source_cache_used=0x40,source_cache_anon=0x80,source_cache_hwlru=0x100};
typedef char source_cache_layout_check[(sizeof(void*)==4&&sizeof(unsigned long)==4&&sizeof(c_item_t)==0x98&&offsetof(c_item_t,name)==0x58&&memory_manager::SECLEVEL_AR_SIZE==256&&CI_MLRU==1&&CI_HW==4&&CI_MEM==8&&CI_NOMLRU==2&&CI_DESTROY==0x10)?1:-1];
struct source_cache_receipt_t {
    uint32_t magic[4],version,size,sequence,status,reason,frame,samples,free_pages,slabs,slots,used_slots;
    uint32_t items,unloaded,live,dirty,referenced,locked_or_fixed,dependent,missing_cpu,noneligible_flags;
    uint32_t eligible,physical,eligible_physical,eligible_cpu,max_eligible_physical;
    uint32_t referenced_retained,referenced_physical,referenced_cpu,cold,cold_physical,cold_cpu;
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
    uint32_t slab_pages,slab_slots,cold_releasable,cold_releasable_physical;
#endif
#if defined(DUKEMP_XBOX_SOURCE_DRAW_MEASURE)
    uint32_t draw_valid,draw_calls,draw_unique,drawn_retained,drawn_physical,drawn_cpu,
        ticker_only,ticker_only_physical,ticker_only_cpu;
#endif
};
#if defined(DUKEMP_XBOX_SOURCE_DRAW_MEASURE)
typedef char source_cache_receipt_width[(sizeof(source_cache_receipt_t)==176&&offsetof(port_xbox_cache_totals,seen)==80)?1:-1];
extern "C" int duke_xbox_draw_marked(uint32_t id,uint32_t index,const void *owner);
extern "C" int duke_xbox_draw_counts(const void *owner,uint32_t *out_calls,uint32_t *out_unique);
extern "C" void duke_xbox_draw_next();
#else
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
typedef char source_cache_receipt_width[(sizeof(source_cache_receipt_t)==156&&offsetof(port_xbox_cache_totals,seen)==80)?1:-1];
#else
typedef char source_cache_receipt_width[(sizeof(source_cache_receipt_t)==140&&offsetof(port_xbox_cache_totals,seen)==80)?1:-1];
#endif
#endif
extern "C" {
__attribute__((aligned(16))) volatile source_cache_receipt_t duke_xbox_source_cache_receipt={
    {0x454b5544,0x43494353,0x314c4758,0x54504352},
#if defined(DUKEMP_XBOX_SOURCE_DRAW_MEASURE)
    3,
#elif defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
    4,
#else
    2,
#endif
    sizeof(source_cache_receipt_t)
};
}
static uint32_t source_cache_frame,source_cache_samples,source_cache_sequence;
static uint32_t sample_source_cache(source_cache_receipt_t &r,port_xbox_cache_totals &t) {
    if(!core)return 1;
    memory_manager &m=core->mm;
#if defined(DUKEMP_XBOX_SOURCE_DRAW_MEASURE)
    r.draw_valid=duke_xbox_draw_counts(&m,&r.draw_calls,&r.draw_unique);
#endif
    r.slabs=m.num_citas;
    if(m.num_citas>4096u||(m.num_citas&&!m.citems))return 2;
    r.slots=m.num_citas*memory_manager::SECLEVEL_AR_SIZE;
    for(unsigned n=0;n<m.num_citas;++n){
        c_item_t *base=m.citems[n];if(!base)return 3;
        bool anon=(base->flags&source_cache_anon)!=0;
        unsigned stride=anon?offsetof(c_item_t,name):sizeof(c_item_t);
        for(unsigned k=0;k<memory_manager::SECLEVEL_AR_SIZE;++k){
            c_item_t *i=(c_item_t*)((char*)base+k*stride);
            if(i->manager!=&m||i->index!=((n<<8)+k)||((i->flags&source_cache_anon)!=0)!=anon)return 4;
            if(!(i->flags&source_cache_used))continue;
            ++r.used_slots;if(!i->ci_ops)return 5;
            c_item_ops &ops=*i->ci_ops;
            if(ops.hw_type!=1||ops.hw_load!=rend_hw_load||ops.hw_free!=rend_hw_free)continue;
            uintptr_t id=(uintptr_t)i->hw_data;
            if(id>=4096u||(id&&(!(i->flags&source_cache_hwlru)||port_xbox_cache_seen(t,(uint32_t)id))))return 6;
#if defined(DUKEMP_XBOX_SOURCE_CACHE_FAST_UNLOADED) && DUKEMP_XBOX_SOURCE_CACHE_FAST_UNLOADED
            // id==0 supplies physical=0 and an all-zero storage descriptor
            // in the original general path. All other fields are unused by
            // its unloaded branch; no backend owner or draw can exist.
            if(!id){if(!port_xbox_cache_add_unloaded(t,i->flags))return 7;continue;}
#endif
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
            uint32_t storage[6]={};
            if(id&&!duke_pbgl_owner_storage((unsigned)id,storage))return 7;
            port_xbox_cache_item z={i->flags,(uint32_t)id,id?storage[2]:0,
#else
            port_xbox_cache_item z={i->flags,(uint32_t)id,id?duke_pbgl_owner_physical((unsigned)id):0,
#endif
                i->size,i->refs,i->hw_refs,i->fixed,i->locked,ops.load&&ops.free,i->mem_data!=0,
                i->parent!=0,i->first_child!=0,i->im_data!=0,i->atime==m.ticker};
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
            const port_xbox_storage_info info={storage[0],storage[1],storage[2],storage[3],storage[4],storage[5]};z.storage=info;
#endif
#if defined(DUKEMP_XBOX_SOURCE_CACHE_MATH_O2)
            if(!duke_xbox_source_cache_add_optimized(t,z))return 7;
#else
            if(!port_xbox_cache_add(t,z))return 7;
#endif
#if defined(DUKEMP_XBOX_SOURCE_DRAW_MEASURE)
            if(r.draw_valid&&z.refs&&port_xbox_cache_retained(z)){
                int draw=duke_xbox_draw_marked(z.id,(uint32_t)i->index,&m);
                if(draw<0)r.draw_valid=0;
                else if(draw){
                    if(!z.current)return 8;
                    ++r.drawn_retained;r.drawn_physical+=z.physical;r.drawn_cpu+=z.source_bytes;
                }else if(z.current){
                    ++r.ticker_only;r.ticker_only_physical+=z.physical;r.ticker_only_cpu+=z.source_bytes;
                }
            }
#endif
        }
    }
    return 0;
}
#if defined(DUKEMP_XBOX_SOURCE_CACHE_EVICT)
#include "xbox_memory.h"
#ifndef DUKEMP_XBOX_SOURCE_CACHE_RESERVE_PAGES
#define DUKEMP_XBOX_SOURCE_CACHE_RESERVE_PAGES 1024u
#endif
static const uint32_t source_reclaim_target_pages=DUKEMP_XBOX_SOURCE_CACHE_RESERVE_PAGES;
extern "C" uint32_t duke_pbgl_owner_absent(unsigned id);
struct source_reclaim_receipt_t {
    uint32_t magic[4],version,size,sequence,status,reason,frame,ticker,target,limit,
      attempts,completed,pages_before,pages_after,selected_bytes,retired_bytes,last_id,last_bytes,last_before,last_after,
      postchecks,absent_checks,scan_nodes,skipped,source_cold,source_cold_bytes,call_total,retired_total;
};
typedef char source_reclaim_width[(sizeof(source_reclaim_receipt_t)==124)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile source_reclaim_receipt_t duke_xbox_source_reclaim_receipt={
    {0x454b5544,0x43455253,0x314c4758,0x54504352},1,sizeof(source_reclaim_receipt_t)
};
}
#if defined(DUKEMP_XBOX_SOURCE_RECLAIM_DETAIL)
struct reclaim_failure_receipt_t {
    uint32_t magic[4],version,size,sequence,status,frame,id,root_mask,link_mask,item_mask,
      flags_before,flags_after,refs_before,refs_after,hw_before,hw_after,process_before,process_after,
      ticker_before,ticker_after,slot_safe,absent_before,physical_after;
};
typedef char reclaim_failure_width[sizeof(reclaim_failure_receipt_t)==104?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile reclaim_failure_receipt_t duke_source_reclaim_failure={
    {0x454b5544,0x4c494146,0x31435253,0x54504352},1,sizeof(reclaim_failure_receipt_t)
};
}
#if defined(DUKEMP_XBOX_SOURCE_RECLAIM_PERSIST)
extern "C" void port_xbox_abort_reason(const char *why);
#endif
static uint32_t reclaim_failure_seq;
#endif
static uint32_t reclaim_seq,reclaim_calls,reclaim_retired;
static void publish_reclaim(const source_reclaim_receipt_t &r) {
    __atomic_store_n(&duke_xbox_source_reclaim_receipt.sequence,++reclaim_seq,__ATOMIC_SEQ_CST);
    const unsigned char *src=(const unsigned char*)&r+7u*sizeof(uint32_t);
    volatile unsigned char *dst=(volatile unsigned char*)&duke_xbox_source_reclaim_receipt+7u*sizeof(uint32_t);
    for(size_t j=0;j<sizeof(r)-7u*sizeof(uint32_t);++j)dst[j]=src[j];
    __atomic_store_n(&duke_xbox_source_reclaim_receipt.sequence,++reclaim_seq,__ATOMIC_RELEASE);
}
static bool reclaim_pages(uint32_t &pages) {
    port_xbox_memory_t v;
    if(!port_xbox_memory_info(&v)||v.page_bytes!=4096u||v.total_pages<source_reclaim_target_pages)return false;
    pages=v.available_pages;return true;
}
// Verify pointer against the exact source-owned slab table BEFORE item dereference.
static bool source_owns_slot(memory_manager &m,const c_item_t *p) {
    if(!p||m.num_citas>4096u||(m.num_citas&&!m.citems))return false;
    uintptr_t a=(uintptr_t)p;
    for(unsigned n=0;n<m.num_citas;++n){
        const c_item_t *b=m.citems[n];if(!b)return false;
        bool anon=(b->flags&source_cache_anon)!=0;
        unsigned stride=anon?offsetof(c_item_t,name):sizeof(c_item_t);
        uintptr_t start=(uintptr_t)b;
        if(a<start||a-start>=stride*memory_manager::SECLEVEL_AR_SIZE)continue;
        uintptr_t off=a-start;if(off%stride)return false;
        return p->manager==&m&&p->index==((n<<8)+off/stride)&&((p->flags&source_cache_anon)!=0)==anon;
    }
    return false;
}
#if defined(DUKEMP_XBOX_SOURCE_SLAB_LOOKUP) && DUKEMP_XBOX_SOURCE_SLAB_LOOKUP
#include "xbox_source_slab_lookup.h"
struct source_slab_index_t {
    port_xbox_slab_lookup lookup;
    c_item_t **table;
    unsigned count;
};
static bool build_source_slab_index(memory_manager &m,source_slab_index_t &out) {
    out.lookup.clear();out.table=m.citems;out.count=m.num_citas;
    if(out.count>port_xbox_slab_lookup::limit||(out.count&&!out.table))return false;
    for(unsigned n=0;n<out.count;++n) {
        const c_item_t *base=out.table[n];if(!base)return false;
        const unsigned stride=(base->flags&source_cache_anon)?offsetof(c_item_t,name):sizeof(c_item_t);
        if(!out.lookup.add((uintptr_t)base,stride,n))return false;
    }
    return true;
}
static bool source_owns_slot_indexed(memory_manager &m,const c_item_t *p,const source_slab_index_t &index) {
    if(!p)return false;
    if(m.citems!=index.table||m.num_citas!=index.count)return source_owns_slot(m,p);
    port_xbox_slab_hit hit;
    if(!index.lookup.find<false>((uintptr_t)p,hit,0))return false;
    const c_item_t *base=m.citems[hit.slab];
    if(!base||(uintptr_t)base!=hit.first)return source_owns_slot(m,p);
    const bool anon=(base->flags&source_cache_anon)!=0;
    const unsigned stride=anon?offsetof(c_item_t,name):sizeof(c_item_t);
    if(stride!=hit.stride)return source_owns_slot(m,p);
    // Exactly the original ownership/slot/anonymous checks, only after range proof.
    return p->manager==&m&&p->index==((hit.slab<<8)+hit.slot)&&((p->flags&source_cache_anon)!=0)==anon;
}
#endif
static bool exact_source_image(const c_item_t *i) {
    return i->ci_ops&&i->ci_ops->hw_type==1&&i->ci_ops->hw_load==rend_hw_load&&i->ci_ops->hw_free==rend_hw_free;
}
static bool is_cold_source_image(memory_manager &m,c_item_t *i) {
    if(!exact_source_image(i))return false;
    uintptr_t id=(uintptr_t)i->hw_data;if(!id||id>=4096u)return false;
    port_xbox_cache_item z={i->flags,(uint32_t)id,0,i->size,i->refs,i->hw_refs,i->fixed,i->locked,
        i->ci_ops->load&&i->ci_ops->free,i->mem_data!=0,i->parent!=0,i->first_child!=0,i->im_data!=0,i->atime==m.ticker};
    const bool cold=port_xbox_cache_retained(z)&&i->refs!=0&&i->atime!=m.ticker;
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
    uint32_t storage[6]={};return cold&&duke_pbgl_owner_storage((unsigned)id,storage)&&storage[5]>0;
#else
    return cold;
#endif
}
// Validate every true tail→head link before acting; select the earliest cold
// candidate according to original source LRU order, not a new sorted cache.
static bool choose_cold(memory_manager &m,unsigned expected_live,c_item_t *&out,source_reclaim_receipt_t &r) {
    out=0;if(!m.hw_types||m.num_hwtypes<=1u||m.num_hwtypes>64u||!m.hw_types[1])return false;
    memory_manager::lru_data &l=m.hw_types[1]->lru;
    if((l.first==0)!=(l.last==0))return false;
    c_item_t *next=0;unsigned count=0,images=0;
#if defined(DUKEMP_XBOX_SOURCE_SLAB_LOOKUP) && DUKEMP_XBOX_SOURCE_SLAB_LOOKUP
    // Single render-thread scan. Rebuild on every actual choose call; never
    // retain across the hw_free callback or change the original full traversal.
    source_slab_index_t index;
    const bool indexed=build_source_slab_index(m,index);
#endif
    for(c_item_t *p=l.last;p;){
        if(count>=m.num_citas*memory_manager::SECLEVEL_AR_SIZE||
#if defined(DUKEMP_XBOX_SOURCE_SLAB_LOOKUP) && DUKEMP_XBOX_SOURCE_SLAB_LOOKUP
           !(indexed?source_owns_slot_indexed(m,p,index):source_owns_slot(m,p))
#else
           !source_owns_slot(m,p)
#endif
        )return false;
        ++count;++r.scan_nodes;
        if(p->hw_lru.next!=next||!(p->flags&source_cache_used)||!(p->flags&source_cache_hwlru)||!p->ci_ops||p->ci_ops->hw_type!=1)return false;
        if(exact_source_image(p)){if(!p->hw_data)return false;++images;}
        if(!out&&is_cold_source_image(m,p))out=p;else ++r.skipped;
        next=p;p=p->hw_lru.prev;
    }
    return next==l.first&&images==expected_live;
}
static void reclaim_source_cache(const source_cache_receipt_t &s,const port_xbox_cache_totals &t) {
    source_reclaim_receipt_t r={};r.frame=s.frame;r.target=source_reclaim_target_pages;r.limit=32;
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
    const uint32_t cold_limit=t.cold_releasable,cold_bytes=t.cold_releasable_physical;
#else
    const uint32_t cold_limit=t.cold,cold_bytes=t.cold_physical;
#endif
    r.source_cold=cold_limit;r.source_cold_bytes=cold_bytes;r.call_total=reclaim_calls;r.retired_total=reclaim_retired;
    uint32_t pages=0;
    if(!reclaim_pages(pages)){r.status=3;r.reason=3;publish_reclaim(r);return;}
    if(pages>=r.target)return;
    r.pages_before=r.pages_after=pages;
    if(s.status!=1||s.reason||s.frame!=source_cache_frame||!core||!renderer||!renderer->current_renderer||!renderer->current_renderer->current_mode||!port_xbox_gl1_live()){r.status=3;r.reason=8;publish_reclaim(r);return;}
    if(rend_bucket_table.get_count()||rend_proto_list.get_count()){r.status=3;r.reason=9;publish_reclaim(r);return;}
    memory_manager &m=core->mm;r.ticker=m.ticker;
    vprocess_t *rp=process_get("__rend_proc");
    if(!rp||rp->state!=PS_alive||rp->pending_signal!=GSIG_none||rp->refs<=0){r.status=3;r.reason=10;publish_reclaim(r);return;}
    if(!cold_limit){r.status=3;r.reason=1;publish_reclaim(r);return;}
    while(r.attempts<r.limit) {
        if(!reclaim_pages(pages)){r.status=3;r.reason=3;break;}
        r.pages_after=pages;if(pages>=r.target){r.status=2;r.reason=0;break;}
        if(r.completed>=cold_limit){r.status=3;r.reason=1;break;}
        if(!core||&core->mm!=&m||m.ticker!=r.ticker||!port_xbox_gl1_live()||process_get("__rend_proc")!=rp||rp->refs<=0||rp->pending_signal!=GSIG_none){r.status=3;r.reason=8;break;}
        c_item_t *i=0;
        if(!choose_cold(m,t.live-r.completed,i,r)){r.status=3;r.reason=4;break;}
        if(!i){r.status=3;r.reason=1;break;}
        if(!source_owns_slot(m,i)||!is_cold_source_image(m,i)){r.status=3;r.reason=5;break;}
        uint32_t id=(uint32_t)(uintptr_t)i->hw_data;
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
        uint32_t storage[6]={};
        uint32_t bytes=duke_pbgl_owner_storage(id,storage)?storage[5]:0;
#else
        uint32_t bytes=duke_pbgl_owner_physical(id);
#endif
        if(!bytes||(bytes&4095u)||bytes>64u*1024u*1024u||duke_pbgl_owner_absent(id)||r.selected_bytes>64u*1024u*1024u-bytes){r.status=3;r.reason=5;break;}
        // All identity fields are original source metadata; no names/content are read.
        unsigned flags=i->flags,refs=i->refs,hwrefs=i->hw_refs,fixed=i->fixed,locked=i->locked,size=i->size,index=i->index,atime=i->atime;
        short prio=i->prio;unsigned hash=i->name_hash;
        c_item_ops *ops=i->ci_ops;void *cpu=i->mem_data,*user=i->user_p;
        c_link_t group=i->group,mlru=i->m_lru;
        c_item_t *newer=i->hw_lru.prev,*older=i->hw_lru.next;
        memory_manager::lru_data &l=m.hw_types[1]->lru;
        c_item_t **slabs=m.citems;unsigned slabcount=m.num_citas;
        int process_refs=rp->refs;r_device_t *rd=renderer;
        r.status=1;r.reason=0;r.last_id=id;r.last_bytes=bytes;r.last_before=pages;r.last_after=0;
        r.selected_bytes+=bytes;++r.attempts;r.call_total=++reclaim_calls;publish_reclaim(r);
        ops->hw_free(i);
        bool same=core&&(&core->mm==&m)&&m.citems==slabs&&m.num_citas==slabcount&&m.ticker==r.ticker&&renderer==rd&&port_xbox_gl1_live()&&source_owns_slot(m,i)&&process_get("__rend_proc")==rp&&rp->refs==process_refs-1;
        bool links=same&&(newer?(source_owns_slot(m,newer)&&newer->hw_lru.next==older):l.first==older)&&(older?(source_owns_slot(m,older)&&older->hw_lru.prev==newer):l.last==newer);
        bool item=links&&i->flags==(flags&~0x104u)&&!i->hw_data&&i->ci_ops==ops&&i->mem_data==cpu&&i->user_p==user&&i->refs==refs&&i->hw_refs==hwrefs&&i->fixed==fixed&&i->locked==locked&&i->size==size&&i->index==index&&i->atime==atime&&i->prio==prio&&i->name_hash==hash&&!i->parent&&!i->first_child&&!i->im_data&&i->group.prev==group.prev&&i->group.next==group.next&&i->m_lru.prev==mlru.prev&&i->m_lru.next==mlru.next;
        if(item)++r.postchecks;
        bool absent=item&&duke_pbgl_owner_absent(id)==1u&&duke_pbgl_owner_physical(id)==0;
        if(absent)++r.absent_checks;
#if defined(DUKEMP_XBOX_SOURCE_RECLAIM_DETAIL)
        if(!item||!absent){
            // Detached postcondition observation only, before the original exact fatal guard.
            reclaim_failure_receipt_t q={};q.status=1;q.frame=r.frame;q.id=id;
            q.flags_before=flags;q.refs_before=refs;q.hw_before=hwrefs;q.process_before=(uint32_t)process_refs;
            q.ticker_before=r.ticker;
            const bool manager_valid=core&&(&core->mm==&m);
            if(!manager_valid)q.root_mask|=1u;
            bool slab_valid=false;
            if(manager_valid){
                slab_valid=m.citems==slabs&&m.num_citas==slabcount;
                if(!slab_valid)q.root_mask|=2u;
                q.ticker_after=m.ticker;if(m.ticker!=r.ticker)q.root_mask|=4u;
            }
            if(renderer!=rd)q.root_mask|=8u;
            if(!port_xbox_gl1_live())q.root_mask|=16u;
            const bool slot_valid=manager_valid&&slab_valid&&source_owns_slot(m,i);
            q.slot_safe=slot_valid?1u:0u;
            if(!slot_valid)q.root_mask|=32u;
            vprocess_t *actual=process_get("__rend_proc");
            if(actual!=rp)q.root_mask|=64u;
            else {q.process_after=(uint32_t)rp->refs;if(rp->refs!=process_refs-1)q.root_mask|=128u;}
            if(same){
                if(!(newer?(source_owns_slot(m,newer)&&newer->hw_lru.next==older):l.first==older))q.link_mask|=1u;
                if(!(older?(source_owns_slot(m,older)&&older->hw_lru.prev==newer):l.last==newer))q.link_mask|=2u;
            }
            if(slot_valid){
                q.flags_after=i->flags;q.refs_after=i->refs;q.hw_after=i->hw_refs;
                if(i->flags!=(flags&~0x104u))q.item_mask|=1u;
                if(i->hw_data)q.item_mask|=2u;
                if(i->ci_ops!=ops)q.item_mask|=4u;
                if(i->mem_data!=cpu)q.item_mask|=8u;
                if(i->user_p!=user)q.item_mask|=16u;
                if(i->refs!=refs)q.item_mask|=32u;
                if(i->hw_refs!=hwrefs)q.item_mask|=64u;
                if(i->fixed!=fixed)q.item_mask|=128u;
                if(i->locked!=locked)q.item_mask|=256u;
                if(i->size!=size)q.item_mask|=512u;
                if(i->index!=index)q.item_mask|=1024u;
                if(i->atime!=atime)q.item_mask|=2048u;
                if(i->prio!=prio)q.item_mask|=4096u;
                if(i->name_hash!=hash)q.item_mask|=8192u;
                if(i->parent)q.item_mask|=16384u;
                if(i->first_child)q.item_mask|=32768u;
                if(i->im_data)q.item_mask|=65536u;
                if(i->group.prev!=group.prev||i->group.next!=group.next)q.item_mask|=131072u;
                if(i->m_lru.prev!=mlru.prev||i->m_lru.next!=mlru.next)q.item_mask|=262144u;
            }
            q.absent_before=absent?1u:0u;
            if(slot_valid&&port_xbox_gl1_live())q.physical_after=duke_pbgl_owner_physical(id);
            __atomic_store_n(&duke_source_reclaim_failure.sequence,++reclaim_failure_seq,__ATOMIC_SEQ_CST);
            const unsigned char *fq=(const unsigned char*)&q+7u*sizeof(uint32_t);
            volatile unsigned char *fd=(volatile unsigned char*)&duke_source_reclaim_failure+7u*sizeof(uint32_t);
            for(size_t j=0;j<sizeof(q)-7u*sizeof(uint32_t);++j)fd[j]=fq[j];
            __atomic_store_n(&duke_source_reclaim_failure.sequence,++reclaim_failure_seq,__ATOMIC_RELEASE);
#if defined(DUKEMP_XBOX_SOURCE_RECLAIM_PERSIST)
            // Persist only the exact named fatal predicates through the existing abort owner.
            char reason[]="reclaim f=00000000 id=00000000 root=00000000 link=00000000 item=00000000 p=00000000 s=0";
            const uint32_t values[6]={q.frame,q.id,q.root_mask,q.link_mask,q.item_mask,q.physical_after};
            const unsigned offsets[6]={10,22,36,50,64,75};
            for(unsigned k=0;k<6;++k)for(unsigned n=0;n<8;++n)reason[offsets[k]+n]="0123456789abcdef"[(values[k]>>(28u-4u*n))&15u];
            reason[86]=q.slot_safe?'1':'0';
            port_xbox_abort_reason(reason);
#endif
            r.status=4;r.reason=6;publish_reclaim(r);error("<rnd> source texture reclaim postcondition");abort();
        }
#else
        if(!item||!absent){r.status=4;r.reason=6;publish_reclaim(r);error("<rnd> source texture reclaim postcondition");abort();}
#endif
        ++r.completed;r.retired_bytes+=bytes;r.retired_total=++reclaim_retired;
        if(!reclaim_pages(pages)){r.status=3;r.reason=7;publish_reclaim(r);return;}
        r.last_after=r.pages_after=pages;publish_reclaim(r);
    }
    if(r.status==1||r.status==0){r.status=r.pages_after>=r.target?2:3;r.reason=r.status==2?0:2;}
    publish_reclaim(r);
}
#endif
static void observe_source_cache() {
    ++source_cache_frame;if(!port_xbox_gl1_live())return;
    uint32_t pages=port_xbox_gl1_free_pages();
    #if defined(DUKEMP_XBOX_SOURCE_CACHE_EVICT)
    if(pages>source_reclaim_target_pages&&(source_cache_frame&31u))return;
#else
    if(pages>512u&&(source_cache_frame&31u))return;
#endif
    source_cache_receipt_t r={};port_xbox_cache_totals t={};
    r.free_pages=pages;r.frame=source_cache_frame;r.samples=++source_cache_samples;
    r.reason=sample_source_cache(r,t);r.status=r.reason?2:1;
    if(!r.reason)memcpy(&r.items,&t.items,offsetof(port_xbox_cache_totals,seen));
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
    if(!r.reason){r.slab_pages=t.storage_account.pages;r.slab_slots=t.storage_account.slots;r.cold_releasable=t.cold_releasable;r.cold_releasable_physical=t.cold_releasable_physical;}
#endif
#if defined(DUKEMP_XBOX_SOURCE_DRAW_MEASURE)
    if(r.reason||!r.draw_valid)memset(&r.draw_valid,0,9*sizeof(uint32_t));
#endif
    __atomic_store_n(&duke_xbox_source_cache_receipt.sequence,++source_cache_sequence,__ATOMIC_SEQ_CST);
    const unsigned char *src=(const unsigned char*)&r+7u*sizeof(uint32_t);
    volatile unsigned char *dst=(volatile unsigned char*)&duke_xbox_source_cache_receipt+7u*sizeof(uint32_t);
    for(size_t j=0;j<sizeof(r)-7u*sizeof(uint32_t);++j)dst[j]=src[j];
    __atomic_store_n(&duke_xbox_source_cache_receipt.sequence,++source_cache_sequence,__ATOMIC_RELEASE);
#if defined(DUKEMP_XBOX_SOURCE_CACHE_EVICT)
    if(!r.reason)reclaim_source_cache(r,t);
#endif
}
#endif
