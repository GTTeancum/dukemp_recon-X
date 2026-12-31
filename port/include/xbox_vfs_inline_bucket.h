#ifndef DUKEMP_XBOX_VFS_INLINE_BUCKET_H
#define DUKEMP_XBOX_VFS_INLINE_BUCKET_H
#include "xbox_vfs_dir_owner.h"
enum {port_vfs_inline_slots=4,port_vfs_inline_words=4,port_vfs_inline_tail_bytes=128};
inline vfs_dirent **port_xbox_vfs_inline_slot(vfs_inode*n,unsigned k){return (vfs_dirent**)((char*)n+sizeof(vfs_inode)+port_vfs_dir_tail_bytes+k*port_vfs_inline_words*sizeof(vfs_dirent*));}
// -2 malformed owner, -1 separate/null, 0..3 exact interior slot.
inline int port_xbox_vfs_inline_kind(vfs_inode*n,vfs_dirent**list){unsigned owner=port_xbox_vfs_dir_storage_kind(n);if(!owner)return -2;if(!list)return -1;uintptr_t a=(uintptr_t)list;if(owner==2){uintptr_t b=(uintptr_t)port_xbox_vfs_inline_slot(n,0);if(a>=b&&a-b<64u){if((a-b)%16u)return -2;return (int)((a-b)/16u);}}return (a&15u)?-2:-1;}
inline bool port_xbox_vfs_inline_scan(vfs_inode*n,unsigned&mask){mask=0;if(!port_xbox_vfs_dir_storage_kind(n))return false;for(unsigned j=0;j<16;++j){vfs_dirent**p=n->hash[j];int k=port_xbox_vfs_inline_kind(n,p);if(k==-2)return false;if(p){for(unsigned i=0;i<j;++i)if(n->hash[i]==p)return false;}if(k>=0){unsigned bit=1u<<(unsigned)k;if(mask&bit)return false;mask|=bit;unsigned z=0;while(z<4&&p[z])++z;if(z==4)return false;}}return true;}
inline vfs_dirent **port_xbox_vfs_inline_take(vfs_inode*n,unsigned mask){if(port_xbox_vfs_dir_storage_kind(n)!=2)return 0;for(unsigned k=0;k<4;++k)if(!(mask&(1u<<k))){vfs_dirent**p=port_xbox_vfs_inline_slot(n,k);for(unsigned j=0;j<4;++j)p[j]=0;return p;}return 0;}
#endif
