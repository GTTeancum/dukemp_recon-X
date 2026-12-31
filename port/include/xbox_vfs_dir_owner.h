#ifndef DUKEMP_XBOX_VFS_DIR_OWNER_H
#define DUKEMP_XBOX_VFS_DIR_OWNER_H
#include "xbox_vfs_inode_owner.h"
#include <stdint.h>
typedef char port_vfs_dir_layout[(sizeof(void*)==4&&sizeof(vfs_inode)==36&&offsetof(vfs_inode,hash)==24&&offsetof(vfs_inode,hash_mask)==28)?1:-1];
enum {port_vfs_dir_buckets=16,port_vfs_dir_tail_bytes=64};
inline vfs_dirent ***port_xbox_vfs_dir_tail(vfs_inode*n){return n?(vfs_dirent***)((char*)n+sizeof(vfs_inode)):0;}
inline unsigned port_xbox_vfs_dir_storage_kind(vfs_inode*n){
    if(!n||((uintptr_t)n&15u)||!n->hash||n->hash_mask!=15||n->ops!=&vfs_dir_ops||!VFS_IS_DIR(n->mode)||n->priv)return 0;
    if(n->hash==port_xbox_vfs_dir_tail(n))return 2;
    return ((uintptr_t)n->hash&15u)?0u:1u;
}
#endif
