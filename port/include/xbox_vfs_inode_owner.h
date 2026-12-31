#ifndef DUKEMP_XBOX_VFS_INODE_OWNER_H
#define DUKEMP_XBOX_VFS_INODE_OWNER_H
#include "prism3d/vfs.h"
#include <stddef.h>
// Ordinary VFS inode and exact opt-in same-lifetime tails.
typedef char port_vfs_inode_layout[(sizeof(void*)==4&&sizeof(vfs_inode)==36&&offsetof(vfs_inode,priv)==32)?1:-1];
inline vfs_inode *port_xbox_vfs_inode_alloc(unsigned tail_bytes) {
    if(tail_bytes!=0u&&tail_bytes!=20u
#if defined(DUKEMP_XBOX_COMPACT_DIR_INODE)
       &&tail_bytes!=64u
#if defined(DUKEMP_XBOX_VFS_INLINE_Q4)
       &&tail_bytes!=128u
#endif
#endif
       )return 0;
    vfs_inode *n=(vfs_inode*)mem_sys_alloc((unsigned)sizeof(vfs_inode)+tail_bytes);
    if(!n)return 0;
    n->refs=1;
    n->links=0;
    n->mount=0;
    n->mode=0;
    n->ops=0;
    n->priv=0;
    return n;
}
// Caller proves actual live inode allocated with the 20-byte tail.
inline void *port_xbox_vfs_zip_tail(vfs_inode *n){return n?(void*)((char*)n+sizeof(vfs_inode)):0;}
#endif
