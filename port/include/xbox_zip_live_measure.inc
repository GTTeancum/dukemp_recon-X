#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_ZIP_LIVE_MEASURE)
#include <stdint.h>
#include <stddef.h>
unsigned int mem_sys_size(void *);
typedef char zip_live_layout[(sizeof(void*)==4&&sizeof(vfs_inode)==36&&sizeof(zip_entry_t)==20&&offsetof(vfs_inode,priv)==32)?1:-1];
struct zip_live_receipt_t {
    uint32_t magic[4],version,size,begins,ends,active,bad,created,released,live,inode_usable,priv_usable;
};
typedef char zip_live_width[(sizeof(zip_live_receipt_t)==60)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile zip_live_receipt_t duke_zip_inode_live_receipt={
    {0x454b5544,0x4f50495a,0x31464c56,0x54504352},1,sizeof(zip_live_receipt_t)
};
}
static void zip_live_begin(){
    __atomic_add_fetch(&duke_zip_inode_live_receipt.begins,1u,__ATOMIC_SEQ_CST);
    __atomic_add_fetch(&duke_zip_inode_live_receipt.active,1u,__ATOMIC_SEQ_CST);
}
static void zip_live_end(){
    __atomic_sub_fetch(&duke_zip_inode_live_receipt.active,1u,__ATOMIC_SEQ_CST);
    __atomic_add_fetch(&duke_zip_inode_live_receipt.ends,1u,__ATOMIC_SEQ_CST);
}
static bool zip_live_sizes(vfs_inode *n,zip_entry_t *e,unsigned &a,unsigned &b){
    if(!n||!e||n->ops!=&zipfs_ops||n->priv!=e||
       ((uintptr_t)n&15u)||((uintptr_t)e&15u)||e==(zip_entry_t*)((char*)n+sizeof(vfs_inode)))return false;
    a=mem_sys_size(n);b=mem_sys_size(e);
    return a>=sizeof(vfs_inode)&&b>=sizeof(zip_entry_t)&&a<=64u*1024u*1024u&&b<=64u*1024u*1024u;
}
static void zip_live_bad(){__atomic_add_fetch(&duke_zip_inode_live_receipt.bad,1u,__ATOMIC_SEQ_CST);}
static void zip_live_create(vfs_inode *n,zip_entry_t *e){
    zip_live_begin();unsigned a=0,b=0;
    if(zip_live_sizes(n,e,a,b)&&n->refs==1&&!n->links&&!n->mount){
        __atomic_add_fetch(&duke_zip_inode_live_receipt.created,1u,__ATOMIC_SEQ_CST);
        uint32_t count=__atomic_fetch_add(&duke_zip_inode_live_receipt.live,1u,__ATOMIC_SEQ_CST);
        uint32_t ia=__atomic_fetch_add(&duke_zip_inode_live_receipt.inode_usable,a,__ATOMIC_SEQ_CST);
        uint32_t ib=__atomic_fetch_add(&duke_zip_inode_live_receipt.priv_usable,b,__ATOMIC_SEQ_CST);
        if(count==0xffffffffu||ia>64u*1024u*1024u-a||ib>64u*1024u*1024u-b)zip_live_bad();
    }else zip_live_bad();
    zip_live_end();
}
static void zip_live_release(unsigned a,unsigned b,bool valid){
    if(valid){
        __atomic_add_fetch(&duke_zip_inode_live_receipt.released,1u,__ATOMIC_SEQ_CST);
        uint32_t count=__atomic_fetch_sub(&duke_zip_inode_live_receipt.live,1u,__ATOMIC_SEQ_CST);
        uint32_t ia=__atomic_fetch_sub(&duke_zip_inode_live_receipt.inode_usable,a,__ATOMIC_SEQ_CST);
        uint32_t ib=__atomic_fetch_sub(&duke_zip_inode_live_receipt.priv_usable,b,__ATOMIC_SEQ_CST);
        if(!count||ia<a||ib<b)zip_live_bad();
    }else zip_live_bad();
    zip_live_end();
}
#endif
