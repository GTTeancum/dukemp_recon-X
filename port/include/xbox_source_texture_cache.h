#ifndef DUKEMP_XBOX_SOURCE_TEXTURE_CACHE_H
#define DUKEMP_XBOX_SOURCE_TEXTURE_CACHE_H
#include <stdint.h>
#include <string.h>
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
#include "xbox_source_storage_account.h"
#endif
struct port_xbox_cache_item {
    uint32_t flags,id,physical,source_bytes,refs,hw_refs,fixed,locked;
    bool callbacks_ready,mem_live,parent,child,transient,current;
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
    port_xbox_storage_info storage;
#endif
};
struct port_xbox_cache_totals {
    uint32_t items,unloaded,live,dirty,referenced,locked_or_fixed,dependent,missing_cpu,noneligible_flags;
    uint32_t eligible,physical,eligible_physical,eligible_cpu,max_eligible_physical;
    uint32_t referenced_retained,referenced_physical,referenced_cpu,cold,cold_physical,cold_cpu;
    uint32_t seen[128]; // IDs 1..4095; fixed, no heap
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
    port_xbox_storage_account storage_account;
    uint32_t cold_releasable,cold_releasable_physical;
#endif
};
#if defined(DUKEMP_XBOX_SOURCE_CACHE_FAST_UNLOADED) && DUKEMP_XBOX_SOURCE_CACHE_FAST_UNLOADED
// Exactly the existing unloaded-item numeric branch. The caller already
// proved the real source slot/owner, zero id and zero backing/storage;
// no callback, GL query or state mutation is added.
inline __attribute__((always_inline)) bool port_xbox_cache_add_unloaded(port_xbox_cache_totals &t,uint32_t flags) {
    if(!(flags&0x40u)||(flags&0x104u))return false;
    ++t.items;++t.unloaded;return true;
}
#endif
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
#if defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
inline bool port_xbox_cache_add(port_xbox_cache_totals&t,const port_xbox_cache_item&i){
 const uint32_t limit=64u*1024u*1024u;
 if(!(i.flags&0x40u))return false;
 if(!i.id){const port_xbox_storage_info&s=i.storage;if(i.physical||(i.flags&0x104u)||s.kind||s.owner_token||s.owner_bytes||s.slot_bytes||s.live_slots||s.release_bytes)return false;++t.items;++t.unloaded;return true;}
 if(i.id>=4096||port_xbox_cache_seen(t,i.id)||!(i.flags&0x100u)||i.storage.owner_bytes!=i.physical)return false;
 const bool e=port_xbox_cache_eligible(i),ref=port_xbox_cache_retained(i)&&i.refs!=0,cold=ref&&!i.current;
 const uint32_t f=(e?DUKEMP_STORE_ELIGIBLE:0u)|(ref?DUKEMP_STORE_REFERENCED:0u)|(cold?DUKEMP_STORE_COLD:0u);
 port_xbox_storage_charge q={};if(!port_xbox_storage_plan(t.storage_account,i.storage,f,q)||t.physical>limit-q.physical)return false;
 if(ref&&(i.source_bytes>limit||t.referenced_cpu>limit-i.source_bytes||t.referenced_physical>limit-q.referenced))return false;
 if(e&&(i.source_bytes>limit||t.eligible_cpu>limit-i.source_bytes||t.eligible_physical>limit-q.eligible))return false;
 if(cold&&(t.cold_cpu>limit-i.source_bytes||t.cold_physical>limit-q.cold||t.cold_releasable_physical>limit-q.cold_releasable))return false;
 if(!port_xbox_storage_commit(t.storage_account,i.storage,f))return false;
 ++t.items;++t.live;t.physical+=q.physical;t.seen[i.id>>5]|=1u<<(i.id&31);
 if(!(i.flags&4u))++t.dirty;
 if(i.refs||i.hw_refs)++t.referenced;
 if(i.fixed||i.locked)++t.locked_or_fixed;
 if(i.parent||i.child||i.transient||(i.flags&0x82u))++t.dependent;
 if(!(i.flags&8u)||!i.mem_live||!i.source_bytes)++t.missing_cpu;
 if(i.flags!=0x14du)++t.noneligible_flags;
 if(e){++t.eligible;t.eligible_cpu+=i.source_bytes;t.eligible_physical+=q.eligible;if(t.max_eligible_physical<i.physical)t.max_eligible_physical=i.physical;}
 if(ref){++t.referenced_retained;t.referenced_physical+=q.referenced;t.referenced_cpu+=i.source_bytes;if(cold){++t.cold;t.cold_physical+=q.cold;t.cold_cpu+=i.source_bytes;if(q.cold_releasable){++t.cold_releasable;t.cold_releasable_physical+=q.cold_releasable;}}}
 return true;
}
#else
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
#endif
