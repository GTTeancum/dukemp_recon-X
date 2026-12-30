#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_VFS_BUCKET_MEASURE)
#include "xbox_vfs_bucket_measure.h"

unsigned int mem_sys_size(void *);
struct vfs_bucket_receipt_t {
    uint32_t magic[4],version,size,begins,ends,active,bad,
      adds,prunes,removes,releases,hash_creates,hash_releases,
      buckets,slots,usable,ideal8,ideal16,hashes,hash_usable;
};
typedef char vfs_bucket_width[sizeof(vfs_bucket_receipt_t)==92?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile vfs_bucket_receipt_t duke_vfs_bucket_receipt={
    {0x454b5544,0x544b4256,0x31464c56,0x54504352},1,sizeof(vfs_bucket_receipt_t)
};
}
static void vfs_bucket_bad(){__atomic_add_fetch(&duke_vfs_bucket_receipt.bad,1u,__ATOMIC_SEQ_CST);}
extern "C" void duke_vfs_bucket_begin(){
    __atomic_add_fetch(&duke_vfs_bucket_receipt.begins,1u,__ATOMIC_SEQ_CST);
    __atomic_add_fetch(&duke_vfs_bucket_receipt.active,1u,__ATOMIC_SEQ_CST);
}
static void vfs_bucket_end(){
    __atomic_sub_fetch(&duke_vfs_bucket_receipt.active,1u,__ATOMIC_SEQ_CST);
    __atomic_add_fetch(&duke_vfs_bucket_receipt.ends,1u,__ATOMIC_SEQ_CST);
}
extern "C" unsigned duke_vfs_bucket_usable(void *owner){
    if(!owner)return 0;
    if((uintptr_t)owner&15u)return 0xffffffffu;
    unsigned n=mem_sys_size(owner);
    return n&&n<=64u*1024u*1024u&&!(n&3u)?n:0xffffffffu;
}
extern "C" unsigned duke_vfs_bucket_slots(const void *base,const void *last,unsigned bytes){
    uintptr_t a=(uintptr_t)base,b=(uintptr_t)last;
    if(!a||b<a||bytes<4u||bytes>64u*1024u*1024u||((b-a)&3u)||b-a>bytes-4u)return 0xffffffffu;
    return (unsigned)((b-a)/4u)+1u;
}
static void vfs_bucket_adjust(volatile uint32_t *p,int32_t delta){
    if(delta>=0){
        uint32_t v=(uint32_t)delta,old=__atomic_fetch_add(p,v,__ATOMIC_SEQ_CST);
        if(v>64u*1024u*1024u||old>64u*1024u*1024u-v)vfs_bucket_bad();
    }else {
        uint32_t v=(uint32_t)(-delta),old=__atomic_fetch_sub(p,v,__ATOMIC_SEQ_CST);
        if(old<v)vfs_bucket_bad();
    }
}
extern "C" void duke_vfs_bucket_commit(unsigned kind,unsigned os,unsigned ob,unsigned ns,unsigned nb){
    port_xbox_vfs_bucket_sample a={os,ob},b={ns,nb};port_xbox_vfs_bucket_delta d;
    if(port_xbox_vfs_bucket_change((port_xbox_vfs_bucket_event)kind,a,b,d)){
        volatile uint32_t *events[4]={&duke_vfs_bucket_receipt.adds,&duke_vfs_bucket_receipt.prunes,&duke_vfs_bucket_receipt.removes,&duke_vfs_bucket_receipt.releases};
        __atomic_add_fetch(events[kind],1u,__ATOMIC_SEQ_CST);
        vfs_bucket_adjust(&duke_vfs_bucket_receipt.buckets,d.owners);
        vfs_bucket_adjust(&duke_vfs_bucket_receipt.slots,d.slots);
        vfs_bucket_adjust(&duke_vfs_bucket_receipt.usable,d.usable);
        vfs_bucket_adjust(&duke_vfs_bucket_receipt.ideal8,d.ideal8);
        vfs_bucket_adjust(&duke_vfs_bucket_receipt.ideal16,d.ideal16);
    }else vfs_bucket_bad();
    vfs_bucket_end();
}
extern "C" void duke_vfs_hash_commit(unsigned old,unsigned now){
    if((old==0)!=(now==0)&&old<=64u*1024u*1024u&&now<=64u*1024u*1024u&&
       !(old&3u)&&!(now&3u)&&(old?old>=64u:now>=64u)){
        __atomic_add_fetch(now?&duke_vfs_bucket_receipt.hash_creates:&duke_vfs_bucket_receipt.hash_releases,1u,__ATOMIC_SEQ_CST);
        vfs_bucket_adjust(&duke_vfs_bucket_receipt.hashes,now?1:-1);
        vfs_bucket_adjust(&duke_vfs_bucket_receipt.hash_usable,(int32_t)now-(int32_t)old);
    }else vfs_bucket_bad();
    vfs_bucket_end();
}
#endif
