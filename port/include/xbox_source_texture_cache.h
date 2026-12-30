#ifndef DUKEMP_XBOX_SOURCE_TEXTURE_CACHE_H
#define DUKEMP_XBOX_SOURCE_TEXTURE_CACHE_H
#include <stdint.h>
#include <string.h>
struct port_xbox_cache_item {
    uint32_t flags,id,physical,source_bytes,refs,hw_refs,fixed,locked;
    bool callbacks_ready,mem_live,parent,child,transient,current;
};
struct port_xbox_cache_totals {
    uint32_t items,unloaded,live,dirty,referenced,locked_or_fixed,dependent,missing_cpu,noneligible_flags;
    uint32_t eligible,physical,eligible_physical,eligible_cpu,max_eligible_physical;
    uint32_t referenced_retained,referenced_physical,referenced_cpu,cold,cold_physical,cold_cpu;
    uint32_t seen[128]; // IDs 1..4095; fixed, no heap
};
inline bool port_xbox_cache_seen(const port_xbox_cache_totals &t,uint32_t id) {
    return id>0&&id<4096&&(t.seen[id>>5]&(1u<<(id&31)))!=0;
}
inline bool port_xbox_cache_retained(const port_xbox_cache_item &i) {
    return i.flags==0x14du&&i.id>0&&i.id<4096&&i.callbacks_ready&&i.mem_live&&i.source_bytes!=0&&
           i.hw_refs==0&&i.fixed==0&&i.locked==0&&!i.parent&&!i.child&&!i.transient;
}
inline bool port_xbox_cache_eligible(const port_xbox_cache_item &i){return port_xbox_cache_retained(i)&&i.refs==0;}
// Input is ONLY a currently CI_USED source item of exact hw_type1 and exact
// rend_hw_load/free callback pair. Caller proves owning slab and live ID.
// False leaves totals untouched; whole sample is invalid, no partial claim.
inline bool port_xbox_cache_add(port_xbox_cache_totals &t,const port_xbox_cache_item &i) {
    const uint32_t limit=64u*1024u*1024u;
    if(!(i.flags&0x40u))return false;
    if(!i.id){if(i.physical||(i.flags&0x104u))return false;++t.items;++t.unloaded;return true;}
    if(i.id>=4096||port_xbox_cache_seen(t,i.id)||!(i.flags&0x100u)||
       !i.physical||(i.physical&4095u)||i.physical>limit||t.physical>limit-i.physical)return false;
    bool e=port_xbox_cache_eligible(i);
    bool ref=port_xbox_cache_retained(i)&&i.refs!=0;
    bool cold=ref&&!i.current;
    if(ref&&(i.source_bytes>limit||t.referenced_cpu>limit-i.source_bytes||t.referenced_physical>limit-i.physical))return false;
    if(e&&(i.source_bytes>limit||t.eligible_cpu>limit-i.source_bytes||t.eligible_physical>limit-i.physical))return false;
    ++t.items;++t.live;t.physical+=i.physical;t.seen[i.id>>5]|=1u<<(i.id&31);
    if(!(i.flags&4u))++t.dirty;
    if(i.refs||i.hw_refs)++t.referenced;
    if(i.fixed||i.locked)++t.locked_or_fixed;
    if(i.parent||i.child||i.transient||(i.flags&0x82u))++t.dependent;
    if(!(i.flags&8u)||!i.mem_live||!i.source_bytes)++t.missing_cpu;
    if(i.flags!=0x14du)++t.noneligible_flags;
    if(e){++t.eligible;t.eligible_cpu+=i.source_bytes;t.eligible_physical+=i.physical;if(t.max_eligible_physical<i.physical)t.max_eligible_physical=i.physical;}
    if(ref){++t.referenced_retained;t.referenced_physical+=i.physical;t.referenced_cpu+=i.source_bytes;if(cold){++t.cold;t.cold_physical+=i.physical;t.cold_cpu+=i.source_bytes;}}
    return true;
}
#endif
