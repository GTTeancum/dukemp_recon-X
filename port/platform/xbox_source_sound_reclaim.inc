// Optional conservative source-owned encoded sound pressure retirement.
#if !defined(DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE) || !DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE
#error "require exact source sound cache measurement"
#endif
extern "C" uint32_t port_xbox_sound_pressure_arm(port_sound_t*);
extern "C" unsigned port_xbox_sound_pressure_state(uint32_t);
struct source_sound_pressure_t {
    uint32_t magic[4],version,size,sequence,status,reason,calls,requests,acks,
      selected_lo,selected_hi,acked_lo,acked_hi,pending_ticket,last_ticket,last_bytes,
      before_pages,after_ack_pages,current_pages,eligible_count,eligible_bytes,active,disabled;
};
_Static_assert(sizeof(source_sound_pressure_t)==104,"source sound pressure receipt");
extern "C" { __attribute__((aligned(16))) volatile source_sound_pressure_t duke_xbox_source_sound_pressure_receipt={
    {0x454b5544,0x50535341,0x314c4758,0x54504352},1,sizeof(source_sound_pressure_t)
}; }
static uint32_t sp_seq,sp_calls,sp_requests,sp_acks,sp_pending,sp_last,sp_bytes,sp_before,sp_after;
static uint32_t sp_eligible_count,sp_eligible_bytes,sp_pause,sp_failure;
static uint64_t sp_selected,sp_acked;
static bool sp_active,sp_disabled;
static void sp_publish(unsigned status,unsigned reason,unsigned pages) {
    volatile source_sound_pressure_t &r=duke_xbox_source_sound_pressure_receipt;
    __atomic_store_n(&r.sequence,++sp_seq,__ATOMIC_SEQ_CST);
    r.status=status;r.reason=reason;r.calls=sp_calls;r.requests=sp_requests;r.acks=sp_acks;
    r.selected_lo=(uint32_t)sp_selected;r.selected_hi=(uint32_t)(sp_selected>>32);
    r.acked_lo=(uint32_t)sp_acked;r.acked_hi=(uint32_t)(sp_acked>>32);
    r.pending_ticket=sp_pending;r.last_ticket=sp_last;r.last_bytes=sp_bytes;
    r.before_pages=sp_before;r.after_ack_pages=sp_after;r.current_pages=pages;
    r.eligible_count=sp_eligible_count;r.eligible_bytes=sp_eligible_bytes;
    r.active=sp_active;r.disabled=sp_disabled;
    __atomic_store_n(&r.sequence,++sp_seq,__ATOMIC_RELEASE);
}
static bool sp_pages(uint32_t &pages) {
    port_xbox_memory_t m;
    if(!port_xbox_memory_info(&m)||m.total_pages!=16384u||m.page_bytes!=4096u||m.available_pages>m.total_pages)return false;
    pages=m.available_pages;return true;
}
static bool sp_slot(memory_manager &m,const c_item_t *i) {
    if(!i||m.num_citas>4096u||(m.num_citas&&!m.citems))return false;
    uintptr_t a=(uintptr_t)i;
    for(unsigned n=0;n<m.num_citas;++n) {
        c_item_t *b=m.citems[n];if(!b)return false;
        const bool anon=(b->flags&0x80u)!=0;
        const unsigned stride=anon?offsetof(c_item_t,name):sizeof(c_item_t);
        uintptr_t first=(uintptr_t)b;
        if(a<first||a-first>=stride*256u)continue;
        const uintptr_t off=a-first;if(off%stride)return false;
        return i->manager==&m&&i->index==((n<<8)+off/stride)&&((i->flags&0x80u)!=0)==anon;
    }
    return false;
}
// Must be identical to the ordinary source cache receipt's strict rule,
// with the same actual sound callback pair and positive encoded ownership.
static bool sp_eligible(memory_manager &m,c_item_t *i,const c_item_ops *ops) {
    return i->ci_ops==ops&&i->flags==0x49u&&!i->refs&&!i->fixed&&!i->locked&&!i->hw_refs&&!i->hw_data&&
        !i->parent&&!i->first_child&&!i->im_data&&!i->user_p&&i->atime!=m.ticker&&
        i->size==sizeof(sound_item_t)&&i->mem_data;
}
// Walk the real original MLRU tail-to-head, validating every link. Select
// first strictly eligible encoded source owner; no new sort/order or pointer.
static bool sp_choose(memory_manager &m,c_item_t *&out,uint32_t &bytes) {
    out=0;bytes=0;
    const c_item_ops *ops=snd_sys_get_sound_ops();
    if(!ops||!ops->free||!ops->load)return false;
    memory_manager::lru_data &l=m.mem_lru;
    if((l.first==0)!=(l.last==0))return false;
    c_item_t *next=0;unsigned count=0;
    for(c_item_t *p=l.last;p;) {
        if(count++>=m.num_citas*256u||!sp_slot(m,p)||p->m_lru.next!=next||
           (p->flags&0x41u)!=0x41u)return false;
        if(!out&&sp_eligible(m,p,ops)){
            uint32_t n=0;
            if(!port_xbox_sound_encoded_bytes(((sound_item_t*)p->mem_data)->sound,&n))return false;
            if(n){out=p;bytes=n;}
        }
        next=p;p=p->m_lru.prev;
    }
    return next==l.first;
}
static void sp_fail(unsigned reason,unsigned pages) {
    if(!sp_failure)sp_failure=reason;sp_disabled=true;sp_active=false;sp_publish(4u,sp_failure,pages);
}
static void ssc_pressure_step() {
    ++sp_calls;uint32_t pages=0;
    if(sp_pending) {
        const unsigned state=port_xbox_sound_pressure_state(sp_pending);
        if(state==2u)return; // actual worker still owns it
        if(state!=3u){sp_pending=0;sp_fail(1u,0);return;}
        ++sp_acks;sp_acked+=sp_bytes;sp_pending=0;
        if(!sp_pages(pages)){sp_fail(2u,0);return;}
        sp_after=pages;sp_publish(sp_disabled?4u:3u,sp_failure,pages);return;
    }
    if(sp_disabled)return;
    if(sp_pause){--sp_pause;return;}
    if(!sp_pages(pages)){sp_fail(2u,0);return;}
    if(pages>=768u){if(sp_active){sp_active=false;sp_publish(1u,8u,pages);}return;}
    if(!sp_active&&pages>=512u)return;
    sp_active=true;
    port_xbox_source_sound_cache_t q={};q.tracked=ssc_tracked;
    if(ssc_scan(q)){sp_fail(3u,pages);return;}
    sp_eligible_count=q.eligible_items;sp_eligible_bytes=q.eligible_bytes;
    if(!q.eligible_bytes){sp_pause=7u;sp_publish(1u,4u,pages);return;}
    if(!ssc_manager){sp_fail(3u,pages);return;}
    memory_manager &m=*ssc_manager;c_item_t *i=0;uint32_t bytes=0;
    if(!sp_choose(m,i,bytes)||!i||!bytes||!sp_slot(m,i)||!sp_eligible(m,i,snd_sys_get_sound_ops())){
        sp_fail(5u,pages);return;
    }
    const unsigned index=i->index,hash=i->name_hash,ticker=m.ticker,tracked=ssc_tracked;
    c_item_t *newer=i->m_lru.prev,*older=i->m_lru.next;c_item_ops *ops=i->ci_ops;
    port_sound_t *s=((sound_item_t*)i->mem_data)->sound;
    const uint32_t ticket=port_xbox_sound_pressure_arm(s);
    if(!ticket){sp_pause=1u;sp_publish(1u,6u,pages);return;}
    sp_pending=sp_last=ticket;sp_bytes=bytes;sp_before=pages;sp_after=0;
    ++sp_requests;sp_selected+=bytes;
    // Original source CI_MEM callback. It queues the existing port_sound_delete
    // and clears the original source ownership; never direct-free any bytes.
    ops->free(i);
    const bool same=(ssc_tracked?ssc_manager==&m:ssc_manager==0)&&ssc_tracked+1u==tracked&&m.ticker==ticker&&sp_slot(m,i)&&
        i->index==index&&i->name_hash==hash&&i->ci_ops==ops&&i->flags==0x40u&&!i->mem_data&&!i->size&&
        !i->refs&&!i->fixed&&!i->locked&&!i->hw_refs&&!i->hw_data&&!i->parent&&!i->first_child&&!i->im_data&&!i->user_p;
    const bool links=same&&
        (newer?(sp_slot(m,newer)&&newer->m_lru.next==older):m.mem_lru.first==older)&&
        (older?(sp_slot(m,older)&&older->m_lru.prev==newer):m.mem_lru.last==newer);
    const unsigned state=port_xbox_sound_pressure_state(ticket);
    if(!links||state<2u){sp_fail(7u,pages);return;}
    sp_publish(2u,0,pages);
}
