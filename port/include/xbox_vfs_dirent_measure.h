#ifndef DUKEMP_XBOX_VFS_DIRENT_MEASURE_H
#define DUKEMP_XBOX_VFS_DIRENT_MEASURE_H
#include <stdint.h>

// Metadata only: this does not own, allocate, move or free any source entry.
// Target layout has 16-byte fixed prefix and ordinary 16-aligned heap owner.
struct port_vfs_dirent_measure_t {
    uint32_t allocs,frees,live,requested,usable,eligible,eligible_usable;
    uint32_t by_slot[16]; // exact 16-byte slot classes: 16..256
};
static inline bool port_vfs_dirent_delta(uint32_t &v,uint32_t n,bool add,uint32_t limit) {
    if(v>limit || (add ? n>limit-v : n>v))return false;
    v=add?v+n:v-n;return true;
}
static inline bool port_vfs_dirent_measure_valid(const port_vfs_dirent_measure_t &s) {
    if(s.allocs<s.frees || s.allocs-s.frees!=s.live ||
       s.requested>s.usable || s.eligible>s.live || s.eligible_usable>s.usable ||
       s.by_slot[0])return false;
    uint64_t sum=0;
    for(unsigned i=1;i<16;++i)sum+=s.by_slot[i];
    return sum==s.eligible &&
        (s.live!=0 || (!s.requested&&!s.usable&&!s.eligible&&!s.eligible_usable)) &&
        (s.eligible!=0 || !s.eligible_usable);
}
static inline bool port_vfs_dirent_measure_change(port_vfs_dirent_measure_t &s,
        int length,uint32_t usable,bool aligned,bool add) {
    const uint32_t limit=64u*1024u*1024u;
    if(!aligned || length<=0 || uint32_t(length)>limit-16u ||
        !port_vfs_dirent_measure_valid(s))return false;
    const uint32_t request=16u+uint32_t(length);
    if(usable<request || usable>limit)return false;
    uint32_t slot=0;
    if(request<=256u) {
        // Pinned ordinary (not mapped), FOOTERS=0, 16-byte dlmalloc.
        // Only model classes whose *minimum* original chunk is one slot larger.
        const uint32_t min_chunk=(request+4u+15u)&~15u;
        if((usable&15u)!=12u || usable<min_chunk-4u)return false;
        const uint32_t compact=(request+15u)&~15u;
        if(min_chunk==compact+16u)slot=compact;
    }
    port_vfs_dirent_measure_t next=s;
    uint32_t &events=add?next.allocs:next.frees;
    if(events==0xffffffffu)return false;
    ++events;
    if(!port_vfs_dirent_delta(next.live,1u,add,limit) ||
       !port_vfs_dirent_delta(next.requested,request,add,limit) ||
       !port_vfs_dirent_delta(next.usable,usable,add,limit))return false;
    if(slot && (!port_vfs_dirent_delta(next.eligible,1u,add,limit) ||
       !port_vfs_dirent_delta(next.eligible_usable,usable,add,limit) ||
       !port_vfs_dirent_delta(next.by_slot[slot/16u-1u],1u,add,limit)))return false;
    if(!port_vfs_dirent_measure_valid(next))return false;
    s=next;return true;
}

// Detached planning arithmetic only. Assumes hypothetical 4096-byte heap
// owner, 128-byte internal metadata and ideal densely packed class pages.
// 4112 is the minimum ordinary allocator chunk for one 4096-byte request.
// Does not predict fragmentation, actual heap mapping, or physical savings.
struct port_vfs_dirent_model_t {
    uint64_t old_minimum,observed_regular_chunks,ideal_class_owner,
             positive_class_delta;
    uint32_t blocks,positive_classes;
};
static inline bool port_vfs_dirent_measure_model(const port_vfs_dirent_measure_t &s,
        port_vfs_dirent_model_t &out) {
    if(!port_vfs_dirent_measure_valid(s))return false;
    port_vfs_dirent_model_t b={0,0,0,0,0,0};
    b.observed_regular_chunks=uint64_t(s.eligible_usable)+uint64_t(s.eligible)*4u;
    for(unsigned i=1;i<16;++i) {
        const uint32_t n=s.by_slot[i];
        if(!n)continue;
        const uint32_t slot=16u*(i+1u),cap=(4096u-128u)/slot;
        const uint32_t blocks=n/cap+(n%cap!=0);
        const uint64_t old=uint64_t(n)*(slot+16u);
        const uint64_t now=uint64_t(blocks)*4112u;
        b.old_minimum+=old;b.ideal_class_owner+=now;b.blocks+=blocks;
        if(old>now){b.positive_class_delta+=old-now;++b.positive_classes;}
    }
    if(b.observed_regular_chunks<b.old_minimum)return false;
    out=b;return true;
}
#endif
