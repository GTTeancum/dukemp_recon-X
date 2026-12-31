// Generated target-copy integration, opt-in metadata only.
#include "xbox_vfs_dirent_measure.h"
extern unsigned int mem_sys_size(void *);
typedef char port_vfs_dirent_prefix_check[(sizeof(void*)==4 &&
          offsetof(vfs_dirent,name)==16)?1:-1];
struct port_vfs_dirent_receipt_t {
    uint32_t magic[4],version,size,sequence,invalid;
    port_vfs_dirent_measure_t live;
};
typedef char port_vfs_dirent_receipt_check[sizeof(port_vfs_dirent_receipt_t)==124?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile port_vfs_dirent_receipt_t
duke_xbox_vfs_dirent_receipt={
    {0x454b5544u,0x544e4544u,0x31534656u,0x54504352u},
    1u,sizeof(port_vfs_dirent_receipt_t),0,0,{0,0,0,0,0,0,0,{0}}
};
}
static uint32_t port_vfs_dirent_measure_busy;
static port_vfs_dirent_measure_t port_vfs_dirent_totals;
static void port_vfs_dirent_measure_event(vfs_dirent *entry,bool add) {
    if(!entry || __atomic_load_n(&duke_xbox_vfs_dirent_receipt.invalid,__ATOMIC_ACQUIRE))return;
    // Do not serialize or alter original operations. Unexpected concurrent
    // observation permanently invalidates measurement, never the source.
    uint32_t expected=0;
    if(!__atomic_compare_exchange_n(&port_vfs_dirent_measure_busy,&expected,1u,
            false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
        __atomic_store_n(&duke_xbox_vfs_dirent_receipt.invalid,1u,__ATOMIC_RELEASE);
        return;
    }
    if(!__atomic_load_n(&duke_xbox_vfs_dirent_receipt.invalid,__ATOMIC_ACQUIRE)){
        uint32_t seq=__atomic_load_n(&duke_xbox_vfs_dirent_receipt.sequence,__ATOMIC_RELAXED);
        if(seq>0xfffffffdu){
            __atomic_store_n(&duke_xbox_vfs_dirent_receipt.invalid,1u,__ATOMIC_RELEASE);
        } else {
            __atomic_store_n(&duke_xbox_vfs_dirent_receipt.sequence,seq+1u,__ATOMIC_SEQ_CST);
            // Source-owned live allocation, never a name/path read.
            unsigned int usable=mem_sys_size(entry);
            if(!port_vfs_dirent_measure_change(port_vfs_dirent_totals,
                    entry->length,usable,((uintptr_t)entry&15u)==0,add)){
                __atomic_store_n(&duke_xbox_vfs_dirent_receipt.invalid,1u,__ATOMIC_RELEASE);
            } else {
                const unsigned char *src=(const unsigned char*)&port_vfs_dirent_totals;
                volatile unsigned char *dst=(volatile unsigned char*)&duke_xbox_vfs_dirent_receipt.live;
                for(unsigned i=0;i<sizeof(port_vfs_dirent_measure_t);++i)dst[i]=src[i];
            }
            __atomic_store_n(&duke_xbox_vfs_dirent_receipt.sequence,seq+2u,__ATOMIC_RELEASE);
        }
    }
    __atomic_store_n(&port_vfs_dirent_measure_busy,0u,__ATOMIC_RELEASE);
}
