#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include "xbox_vfs_dir_owner.h"
extern "C" size_t dlmalloc_footprint(void),dlmalloc_usable_size(void*);
extern "C" int dlmalloc_trim(size_t);
extern void vfs_prune(vfs_inode*,vfs_mount*);
enum{N=3293,CAP=1<<18};
struct sample_t{uint32_t footprint,pages,usable,owners;};
struct receipt_t{uint32_t magic,version,size,seq,status,checks,hold,compact,created,released,leaf_released,entry_checks,readbacks,retained,alloc_calls,realloc_calls,owners_alloc,owners_free,trim;sample_t before,full,retained_sample,closed,trimmed;};
extern "C" {alignas(16) volatile receipt_t duke_directory_owner_fixture={0x52494444,1,sizeof(receipt_t),0,0,0,0,
#ifdef DUKEMP_XBOX_COMPACT_DIR_INODE
1,
#else
0,
#endif
};}
static volatile receipt_t&r=duke_directory_owner_fixture;
static vfs_inode*nodes[N];static vfs_file*files[N];
struct slot{uintptr_t key;uint32_t usable;};static slot owners[CAP];static uint32_t live_owners,live_usable;
static void finish(){r.status=r.hold?2:1;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
static void req(bool ok){++r.checks;if(!ok){r.hold=r.checks;finish();}}
static unsigned locate(uintptr_t key,bool insert){unsigned first=CAP,j=(unsigned)(((key>>4)*2654435761u)&(CAP-1));for(unsigned i=0;i<CAP;++i,j=(j+1)&(CAP-1)){uintptr_t k=owners[j].key;if(k==key)return j;if(k==1&&first==CAP)first=j;if(!k)return insert?(first==CAP?j:first):CAP;}return insert?first:CAP;}
static void add_owner(void*p){uintptr_t k=(uintptr_t)p;req(k>1&&!(k&15));unsigned j=locate(k,true);req(j<CAP&&owners[j].key!=k);size_t z=dlmalloc_usable_size(p);req(z&&z<=UINT32_MAX-live_usable);owners[j]={k,(uint32_t)z};++live_owners;live_usable+=(uint32_t)z;}
static void remove_owner(void*p){unsigned j=locate((uintptr_t)p,false);req(j<CAP&&owners[j].key==(uintptr_t)p&&live_usable>=owners[j].usable&&live_owners);live_usable-=owners[j].usable;--live_owners;owners[j]={1,0};}
extern "C" void*mem_sys_alloc(unsigned n){void*p=malloc(n);req(p);add_owner(p);++r.alloc_calls;++r.owners_alloc;return p;}
extern "C" void*mem_sys_realloc(void*p,unsigned n){bool had=p!=0;if(had)remove_owner(p);void*q=realloc(p,n);req(q);add_owner(q);++r.realloc_calls;if(!had)++r.owners_alloc;return q;}
extern "C" void mem_sys_free(void*p){if(!p)return;remove_owner(p);free(p);++r.owners_free;}
extern "C" void error(const char*,...){req(false);}
static void sample(volatile sample_t&s){MM_STATISTICS m={};m.Length=sizeof(m);req(NT_SUCCESS(MmQueryStatistics(&m)));s.footprint=(uint32_t)dlmalloc_footprint();s.pages=m.AvailablePages;s.usable=live_usable;s.owners=live_owners;}
static vfs_ops leaf_ops={};static void leaf_release(vfs_inode*n){req(n&&n->refs==0&&n->ops==&leaf_ops);++r.leaf_released;vfs_free_inode(n);}
static vfs_dirent*add_leaf(vfs_inode*n,const char*name,int order){vfs_dirent*e=vfs_new_dirent(name,(int)strlen(name));req(!VFS_IS_ERR(e));vfs_inode*f=vfs_new_inode();req(f&&f->refs==1);f->mode=_S_IFREG;f->ops=&leaf_ops;e->inode=f;e->order=order;vfs_add_dirent(n,e);return e;}
static const char expected[]={ 'a',0,'q',0,'a','a',0,'e',0,'.','.',0,'.',0 };
static void readback(vfs_file*f){char out[32];memset(out,0x5a,sizeof(out));f->pos=0;req(f->inode->ops->read(f,out,sizeof(out),&f->pos)==sizeof(expected)&&f->pos==sizeof(expected)&&!memcmp(out,expected,sizeof(expected))&&out[sizeof(expected)]==0x5a&&!f->names[sizeof(expected)]);++r.readbacks;}
static vfs_inode*populate(bool separate){vfs_inode*n=separate?vfs_new_inode():vfs_new_dir();req(n);if(separate)vfs_make_dir(n);req(n->refs==2&&n->mode==_S_IFDIR&&n->hash_mask==15&&!n->priv&&n->ops==&vfs_dir_ops);unsigned kind=port_xbox_vfs_dir_storage_kind(n);req(kind==(separate?1u:(r.compact?2u:1u)));n->links=1;vfs_dirent*up=vfs_new_dirent("..",2);up->inode=n;up->order=0x7fff;vfs_add_dirent(n,up);++n->refs;vfs_dirent*a1=add_leaf(n,"a",1),*a3=add_leaf(n,"a",3),*a3n=add_leaf(n,"a",3),*q=add_leaf(n,"q",0);add_leaf(n,"aa",0);add_leaf(n,"e",0);vfs_dirent**b=n->hash[1];req(b[0]==a3n&&b[1]==a3&&b[2]==a1&&b[3]==q&&!b[4]);++r.entry_checks;return n;}
static void prune(vfs_inode*n,bool retained){n->links=0;vfs_prune(n,0);req(n->refs==(retained?2:1));for(int j=0;j<16;++j)req(!n->hash[j]||!n->hash[j][0]);}
int main(){leaf_ops.release=leaf_release;vfs_inode*extra=populate(true);vfs_file*f=extra->ops->open(extra,_O_RDONLY,0);req(!VFS_IS_ERR(f));readback(f);req(!extra->ops->close(f));prune(extra,false);extra->ops->release(extra);req(!live_owners&&!live_usable);sample(r.before);uint32_t ac=r.owners_alloc,fc=r.owners_free,leaves=r.leaf_released,reads=r.readbacks;for(unsigned i=0;i<N;++i){vfs_inode*n=populate(false);nodes[i]=n;++r.created;vfs_file*f=n->ops->open(n,_O_RDONLY,0);req(!VFS_IS_ERR(f));readback(f);if(i%3==0){files[i]=f;++r.retained;}else req(!n->ops->close(f));}sample(r.full);for(unsigned i=0;i<N;++i){vfs_inode*n=nodes[i];prune(n,files[i]!=0);req(vfs_put_inode(n,1)==(files[i]?1:0));if(!files[i]){nodes[i]=0;++r.released;}}sample(r.retained_sample);for(unsigned i=0;i<N;i+=3){vfs_file*f=files[i];req(f&&f->inode==nodes[i]&&nodes[i]->refs==1);readback(f);req(!nodes[i]->ops->close(f));files[i]=0;nodes[i]=0;++r.released;}
req(r.created==N&&r.released==N&&r.retained==1098&&r.readbacks-reads==4391&&r.leaf_released-leaves==19758&&r.owners_alloc-ac==r.owners_free-fc&&!live_usable&&!live_owners);sample(r.closed);r.trim=dlmalloc_trim(0);sample(r.trimmed);req(r.trim<=1&&r.trimmed.footprint<=r.closed.footprint);finish();}
