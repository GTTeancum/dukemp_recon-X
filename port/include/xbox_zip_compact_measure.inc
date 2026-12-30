#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_COMPACT_ZIP_INODE)
#if defined(DUKEMP_XBOX_ZIP_LIVE_MEASURE)
#error separate-owner ZIP measurement is incompatible with contiguous owner
#endif
#include "xbox_vfs_inode_owner.h"
#include <stdint.h>
#include <stddef.h>
unsigned int mem_sys_size(void *);
typedef char zip_compact_layout[(sizeof(void*)==4&&sizeof(vfs_inode)==36&&sizeof(zip_entry_t)==20&&__alignof__(zip_entry_t)==4&&offsetof(vfs_inode,priv)==32)?1:-1];
struct zip_compact_receipt_t {
    uint32_t magic[4],version,size,begins,ends,active,bad,created,released,live,owner_usable,tail_bytes;
};
typedef char zip_compact_width[(sizeof(zip_compact_receipt_t)==60)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile zip_compact_receipt_t duke_zip_inode_compact_receipt={
    {0x454b5544,0x4350495a,0x31464c56,0x54504352},1,sizeof(zip_compact_receipt_t)
};
}
static void zip_compact_begin(){
    __atomic_add_fetch(&duke_zip_inode_compact_receipt.begins,1u,__ATOMIC_SEQ_CST);
    __atomic_add_fetch(&duke_zip_inode_compact_receipt.active,1u,__ATOMIC_SEQ_CST);
}
static void zip_compact_end(){
    __atomic_sub_fetch(&duke_zip_inode_compact_receipt.active,1u,__ATOMIC_SEQ_CST);
    __atomic_add_fetch(&duke_zip_inode_compact_receipt.ends,1u,__ATOMIC_SEQ_CST);
}
static void zip_compact_bad(){__atomic_add_fetch(&duke_zip_inode_compact_receipt.bad,1u,__ATOMIC_SEQ_CST);}
static bool zip_compact_size(vfs_inode *n,unsigned &bytes){
    if(!n||n->ops!=&zipfs_ops||!n->priv||((uintptr_t)n&15u)||
       n->priv!=port_xbox_vfs_zip_tail(n)||((uintptr_t)n->priv&3u))return false;
    // Only actual allocation base; the private tail is NEVER an allocator owner.
    bytes=mem_sys_size(n);
    return bytes>=sizeof(vfs_inode)+sizeof(zip_entry_t)&&bytes<=64u*1024u*1024u;
}
static void zip_compact_create(vfs_inode *n){
    zip_compact_begin();unsigned bytes=0;
    if(!zip_compact_size(n,bytes)||n->refs!=1||n->links||n->mount){
        zip_compact_bad();zip_compact_end();error("<zipfs> contiguous inode owner invalid");abort();
    }
    __atomic_add_fetch(&duke_zip_inode_compact_receipt.created,1u,__ATOMIC_SEQ_CST);
    uint32_t count=__atomic_fetch_add(&duke_zip_inode_compact_receipt.live,1u,__ATOMIC_SEQ_CST);
    uint32_t old=__atomic_fetch_add(&duke_zip_inode_compact_receipt.owner_usable,bytes,__ATOMIC_SEQ_CST);
    uint32_t tail=__atomic_fetch_add(&duke_zip_inode_compact_receipt.tail_bytes,sizeof(zip_entry_t),__ATOMIC_SEQ_CST);
    if(count==0xffffffffu||old>64u*1024u*1024u-bytes||tail>64u*1024u*1024u-sizeof(zip_entry_t))zip_compact_bad();
    zip_compact_end();
}
static void zip_compact_retire(unsigned bytes){
    __atomic_add_fetch(&duke_zip_inode_compact_receipt.released,1u,__ATOMIC_SEQ_CST);
    uint32_t count=__atomic_fetch_sub(&duke_zip_inode_compact_receipt.live,1u,__ATOMIC_SEQ_CST);
    uint32_t old=__atomic_fetch_sub(&duke_zip_inode_compact_receipt.owner_usable,bytes,__ATOMIC_SEQ_CST);
    uint32_t tail=__atomic_fetch_sub(&duke_zip_inode_compact_receipt.tail_bytes,sizeof(zip_entry_t),__ATOMIC_SEQ_CST);
    if(!count||old<bytes||tail<sizeof(zip_entry_t))zip_compact_bad();
    zip_compact_end();
}
#endif
