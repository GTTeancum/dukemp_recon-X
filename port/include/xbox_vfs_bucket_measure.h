#ifndef DUKEMP_XBOX_VFS_BUCKET_MEASURE_H
#define DUKEMP_XBOX_VFS_BUCKET_MEASURE_H
#include <stdint.h>
// Pure metadata validation for existing VFS list events. No pointer reads,
// allocation, capacity policy changes or directory/name traversal.
struct port_xbox_vfs_bucket_sample { uint32_t slots,usable; }; // slots include NULL terminator; 0/0 means absent
struct port_xbox_vfs_bucket_delta { int32_t owners,slots,usable,ideal8,ideal16; };
enum port_xbox_vfs_bucket_event { PB_ADD,PB_PRUNE,PB_REMOVE_ONE,PB_RELEASE_EMPTY };
inline bool port_xbox_vfs_bucket_shape(const port_xbox_vfs_bucket_sample &s){
    const uint32_t limit=64u*1024u*1024u;
    return !s.slots?s.usable==0:
        s.slots<=limit/4u-16u&&s.usable<=limit&&!(s.usable&3u)&&s.usable>=s.slots*4u;
}
inline uint32_t port_xbox_vfs_bucket_ideal(uint32_t slots,uint32_t quantum){
    return ((slots+quantum-1u)&~(quantum-1u))*4u;
}
// Actual original growth quantum remains 16. Ideal current occupancy at
// quantum8/16 is a lower bound on pointer storage, NOT a physical saving.
inline bool port_xbox_vfs_bucket_change(port_xbox_vfs_bucket_event kind,
    const port_xbox_vfs_bucket_sample &old,const port_xbox_vfs_bucket_sample &now,
    port_xbox_vfs_bucket_delta &out){
    if(!port_xbox_vfs_bucket_shape(old)||!port_xbox_vfs_bucket_shape(now))return false;
    switch(kind){
    case PB_ADD:
        if(!old.slots){if(now.slots!=2u||now.usable<64u)return false;}
        else {
            if(now.slots!=old.slots+1u)return false;
            if(old.slots&15u){if(now.usable!=old.usable)return false;}
            else if(now.usable<(old.slots+16u)*4u)return false;
        }
        break;
    case PB_PRUNE:
        if(!old.slots||!now.slots||now.slots>old.slots||now.usable!=old.usable)return false;
        break;
    case PB_REMOVE_ONE:
        if(old.slots<2u||now.slots!=old.slots-1u||now.usable!=old.usable)return false;
        break;
    case PB_RELEASE_EMPTY:
        if(old.slots!=1u||now.slots||now.usable)return false;
        break;
    default:return false;
    }
    port_xbox_vfs_bucket_delta d={(int32_t)(now.slots!=0)-(int32_t)(old.slots!=0),
        (int32_t)now.slots-(int32_t)old.slots,(int32_t)now.usable-(int32_t)old.usable,
        (int32_t)port_xbox_vfs_bucket_ideal(now.slots,8u)-(int32_t)port_xbox_vfs_bucket_ideal(old.slots,8u),
        (int32_t)port_xbox_vfs_bucket_ideal(now.slots,16u)-(int32_t)port_xbox_vfs_bucket_ideal(old.slots,16u)};
    out=d;return true;
}
#endif
