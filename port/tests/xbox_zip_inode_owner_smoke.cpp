#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include "xbox_vfs_inode_owner.h"
extern "C" size_t dlmalloc_footprint(void);
extern "C" size_t dlmalloc_usable_size(void *);
extern "C" int dlmalloc_trim(size_t);
struct entry_t{unsigned short method;int packed_size,size;long offset,data;};
static_assert(sizeof(entry_t)==20&&offsetof(entry_t,packed_size)==4&&alignof(entry_t)==4,"entry layout");
enum { N=8192 };
struct sample_t{uint32_t footprint,pages,usable;};
struct receipt_t{uint32_t magic,version,size,status,checks,failed,compact,created,released,readbacks,owners_alloc,owners_free,live,peak,trim;sample_t before,full,retained,closed,trimmed;};
extern "C" {alignas(16) volatile receipt_t duke_zip_inode_fixture={0x4f5a4d44,1,sizeof(receipt_t),0,0,0,
#if defined(DUKEMP_ZIP_COMPACT)
1,
#else
0,
#endif
0,0,0,0,0,0,0,0,{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0}};}
static volatile receipt_t &r=duke_zip_inode_fixture;
static vfs_inode *nodes[N];
static uint32_t usable;
static vfs_ops ops;
static vfs_mount mount_owner;
static void finish(){__atomic_thread_fence(__ATOMIC_SEQ_CST);r.status=r.failed?2:1;for(;;)Sleep(1000);}
static void req(bool v){++r.checks;if(!v){++r.failed;finish();}}
extern "C" void *mem_sys_alloc(unsigned n){void *p=malloc(n);if(p){++r.owners_alloc;usable+=(uint32_t)dlmalloc_usable_size(p);}return p;}
extern "C" void mem_sys_free(void *p){if(p){usable-=(uint32_t)dlmalloc_usable_size(p);++r.owners_free;free(p);}}
static void sample(volatile sample_t&s){MM_STATISTICS m;memset(&m,0,sizeof(m));m.Length=sizeof(m);req(NT_SUCCESS(MmQueryStatistics(&m)));s.footprint=(uint32_t)dlmalloc_footprint();s.pages=m.AvailablePages;s.usable=usable;}
static void release(vfs_inode*n){req(n&&n->refs<=0&&n->ops==&ops&&n->priv);
#if defined(DUKEMP_ZIP_COMPACT)
req(n->priv==port_xbox_vfs_zip_tail(n));
#else
req(n->priv!=port_xbox_vfs_zip_tail(n));mem_sys_free(n->priv);
#endif
mem_sys_free(n);++r.released;--r.live;}
static void drop(vfs_inode*n){if(--n->refs<=0)n->ops->release(n);}
static void verify(vfs_inode*n,unsigned i,long data){entry_t*e=(entry_t*)n->priv;req(n->ops==&ops&&n->mode==0&&e&&e->method==(i&1?8:0)&&e->packed_size==(int)(i+100)&&e->size==(int)(i+200)&&e->offset==(long)(i*37u)&&e->data==data);++r.readbacks;}
int main(){ops.release=release;req(!port_xbox_vfs_inode_alloc(21));sample(r.before);
 for(unsigned i=0;i<N;++i){
#if defined(DUKEMP_ZIP_COMPACT)
  vfs_inode*n=port_xbox_vfs_inode_alloc(20);req(n);entry_t*e=(entry_t*)port_xbox_vfs_zip_tail(n);req(((uintptr_t)e&3u)==0&&dlmalloc_usable_size(n)>=56);
#else
  vfs_inode*n=port_xbox_vfs_inode_alloc(0);req(n);entry_t*e=(entry_t*)mem_sys_alloc(sizeof(entry_t));req(e&&((uintptr_t)e&3u)==0&&dlmalloc_usable_size(n)>=36&&dlmalloc_usable_size(e)>=20);
#endif
  req(((uintptr_t)n&15u)==0&&n->refs==1&&!n->links&&!n->mount&&!n->mode&&!n->ops&&!n->priv);n->ops=&ops;n->priv=e;e->method=(i&1?8:0);e->packed_size=(int)(i+100);e->size=(int)(i+200);e->offset=(long)(i*37u);e->data=0;nodes[i]=n;++r.created;++r.live;if(r.live>r.peak)r.peak=r.live;
  n->mount=&mount_owner;++n->links;++n->refs;verify(n,i,0);
  if(i%3u==0){++n->refs;e->data=(long)(i+1u);}
 }
 sample(r.full);
 for(unsigned i=0;i<N;++i){vfs_inode*n=nodes[i];verify(n,i,i%3u==0?(long)(i+1u):0);--n->links;drop(n);n->mount=0;drop(n);if(i%3u)nodes[i]=0;}
 sample(r.retained);req(r.live==(N+2)/3);
 for(unsigned i=0;i<N;i+=3){vfs_inode*n=nodes[i];req(n->refs==1&&!n->links&&!n->mount);verify(n,i,(long)(i+1u));drop(n);nodes[i]=0;}
 req(!r.live&&!usable&&r.created==r.released&&r.owners_alloc==r.owners_free);sample(r.closed);r.trim=(uint32_t)dlmalloc_trim(0);sample(r.trimmed);req(r.trim<=1&&r.trimmed.footprint<=r.closed.footprint);finish();return 0;}
