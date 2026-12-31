#ifndef DUKEMP_XBOX_SOURCE_STORAGE_ACCOUNT_H
#define DUKEMP_XBOX_SOURCE_STORAGE_ACCOUNT_H
#include <stdint.h>
#if __cplusplus >= 201402L
#define DUKEMP_STORAGE_INLINE constexpr inline
#else
#define DUKEMP_STORAGE_INLINE inline
#endif
enum { DUKEMP_STORE_ELIGIBLE=1u, DUKEMP_STORE_REFERENCED=2u, DUKEMP_STORE_COLD=4u };
struct port_xbox_storage_info {
    uint32_t kind,owner_token,owner_bytes,slot_bytes,live_slots,release_bytes;
};
struct port_xbox_storage_account {
    uint64_t seen[4]; // total, eligible, referenced, cold: unique actual owner per subset
    uint8_t slot_class[64],live_slots[64],observed_slots[64];
    uint32_t pages,slots; // unique shared pages, logical source slots observed
};
struct port_xbox_storage_charge {
    uint32_t physical,eligible,referenced,cold,cold_releasable;
};
// Pure plan. False leaves the output and account untouched. Categories are
// actual backing touched by the respective logical items and can overlap.
DUKEMP_STORAGE_INLINE bool port_xbox_storage_plan(const port_xbox_storage_account &a,
        const port_xbox_storage_info &i,uint32_t flags,port_xbox_storage_charge &out) {
    const uint32_t limit=64u*1024u*1024u;
    if((flags&~7u)||((flags&DUKEMP_STORE_ELIGIBLE)&&(flags&DUKEMP_STORE_REFERENCED))||
       ((flags&DUKEMP_STORE_COLD)&&!(flags&DUKEMP_STORE_REFERENCED))||
       !i.owner_bytes||(i.owner_bytes&4095u)||i.owner_bytes>limit||
       !i.slot_bytes||i.slot_bytes>i.owner_bytes)return false;
    port_xbox_storage_charge q={};
    if(i.kind==1u) {
        if(i.owner_token||i.live_slots!=1u||i.release_bytes!=i.owner_bytes)return false;
        q.physical=i.owner_bytes;
        q.eligible=(flags&DUKEMP_STORE_ELIGIBLE)?i.owner_bytes:0;
        q.referenced=(flags&DUKEMP_STORE_REFERENCED)?i.owner_bytes:0;
        q.cold=(flags&DUKEMP_STORE_COLD)?i.owner_bytes:0;
        q.cold_releasable=q.cold;
    } else if(i.kind==2u) {
        if(!i.owner_token||i.owner_token>64u||i.owner_bytes!=4096u||
           (i.slot_bytes!=256u&&i.slot_bytes!=512u&&i.slot_bytes!=1024u&&i.slot_bytes!=2048u)||
           !i.live_slots||i.live_slots>4096u/i.slot_bytes||
           i.release_bytes!=(i.live_slots==1u?4096u:0u)||a.pages>64u||a.slots>=1024u)return false;
        const uint32_t j=i.owner_token-1u,cl=i.slot_bytes==256u?1u:i.slot_bytes==512u?2u:i.slot_bytes==1024u?3u:4u;
        const uint64_t bit=((uint64_t)1u)<<j;
        const bool seen=(a.seen[0]&bit)!=0;
        if(seen) {
            if(a.slot_class[j]!=cl||a.live_slots[j]!=i.live_slots||
               !a.observed_slots[j]||a.observed_slots[j]>=i.live_slots)return false;
        } else if(a.pages==64u||a.slot_class[j]||a.live_slots[j]||a.observed_slots[j]||
                  ((a.seen[1]|a.seen[2]|a.seen[3])&bit))return false;
        q.physical=seen?0u:4096u;
        q.eligible=(flags&DUKEMP_STORE_ELIGIBLE)&&!(a.seen[1]&bit)?4096u:0u;
        q.referenced=(flags&DUKEMP_STORE_REFERENCED)&&!(a.seen[2]&bit)?4096u:0u;
        q.cold=(flags&DUKEMP_STORE_COLD)&&!(a.seen[3]&bit)?4096u:0u;
        q.cold_releasable=(flags&DUKEMP_STORE_COLD)?i.release_bytes:0u;
    } else return false;
    out=q;return true;
}
// Call only after source identity and all surrounding source-total overflow
// checks. Revalidate before mutation; no caller-supplied charge is trusted.
DUKEMP_STORAGE_INLINE bool port_xbox_storage_commit(port_xbox_storage_account &a,
        const port_xbox_storage_info &i,uint32_t flags) {
    port_xbox_storage_charge q={};
    if(!port_xbox_storage_plan(a,i,flags,q))return false;
    if(i.kind==1u)return true;
    const uint32_t j=i.owner_token-1u;
    const uint64_t bit=((uint64_t)1u)<<j;
    if(!(a.seen[0]&bit)) {
        a.slot_class[j]=(uint8_t)(i.slot_bytes==256u?1u:i.slot_bytes==512u?2u:i.slot_bytes==1024u?3u:4u);
        a.live_slots[j]=(uint8_t)i.live_slots;
        a.seen[0]|=bit;++a.pages;
    }
    ++a.observed_slots[j];++a.slots;
    if(flags&DUKEMP_STORE_ELIGIBLE)a.seen[1]|=bit;
    if(flags&DUKEMP_STORE_REFERENCED)a.seen[2]|=bit;
    if(flags&DUKEMP_STORE_COLD)a.seen[3]|=bit;
    return true;
}
#undef DUKEMP_STORAGE_INLINE
#endif
