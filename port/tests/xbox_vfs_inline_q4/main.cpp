#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include "xbox_vfs_dir_owner.h"
#if defined(DUKEMP_XBOX_VFS_INLINE_Q4)
#include "xbox_vfs_inline_bucket.h"
#endif
extern "C" size_t dlmalloc_footprint(void),dlmalloc_usable_size(void*);
extern "C" int dlmalloc_trim(size_t);
extern void vfs_prune(vfs_inode*,vfs_mount*);
enum{N=3293,CAP=1<<18};
struct sample_t{uint32_t footprint,pages,usable,owners;};
struct receipt_t{uint32_t magic,version,size,seq,status,checks,hold,compact,created,released,leaf_released,entry_checks,readbacks,retained,alloc_calls,realloc_calls,owners_alloc,owners_free,trim;uint32_t inline_enabled,skew,buckets,entries,inline_hist[5],inline_slots,inline_births,inline_migrations,external_lists;sample_t before,full,retained_sample,closed,trimmed;};
extern "C" {alignas(16) volatile receipt_t duke_inline_q4_fixture={0x52494444,1,sizeof(receipt_t),0,0,0,0,
#ifdef DUKEMP_XBOX_COMPACT_DIR_INODE
1,
#else
0,
#endif
};}
static volatile receipt_t&r=duke_inline_q4_fixture;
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
static unsigned ordinal;static unsigned char expected[N][64],expected_len[N];
static unsigned target_count(unsigned q){return q<157?16:q<324?8:q<4698?2:1;}
static unsigned bins_for(unsigned i){
#if DUKEMP_INLINE_SKEW
return i<641?16u:i==641?3u:2u;
#else
return i<2389?5u:4u;
#endif
}
static int kind(vfs_inode*n,unsigned b){
#if defined(DUKEMP_XBOX_VFS_INLINE_Q4)
int k=port_xbox_vfs_inline_kind(n,n->hash[b]);req(k!=-2);return k;
#else
(void)n;(void)b;return -1;
#endif
}
static void moved(vfs_inode*n,unsigned b,int before,bool was_null){int after=kind(n,b);if(was_null&&after>=0)++r.inline_births;else if(before>=0&&after<0)++r.inline_migrations;else if(before>=0)req(after==before);}
static void readback(vfs_file*f,unsigned i){char out[80];memset(out,0x5a,sizeof(out));f->pos=0;unsigned len=expected_len[i];req(f->inode->ops->read(f,out,sizeof(out),&f->pos)==len&&f->pos==len&&!memcmp(out,expected[i],len)&&out[len]==0x5a&&!f->names[len]);++r.readbacks;}
static vfs_inode*populate(unsigned i){vfs_inode*n=vfs_new_dir();req(n&&n->refs==2&&n->mode==_S_IFDIR&&n->hash_mask==15&&!n->priv);moved(n,14,-1,true);vfs_dirent*dot=n->hash[14][0];n->links=1;vfs_dirent*up=vfs_new_dirent("..",2);up->inode=n;up->order=0x7fff;vfs_add_dirent(n,up);++n->refs;moved(n,12,-1,true);
 unsigned bins=bins_for(i),which[16]={14,12},target[16]={};unsigned nb=2;for(unsigned b=0;b<16&&nb<bins;++b)if(b!=12&&b!=14)which[nb++]=b;req(nb==bins);
 for(unsigned j=0;j<bins;++j){unsigned b=which[j],num=target_count(ordinal++);target[b]=num;r.entries+=num;++r.buckets;unsigned old=(b==14||b==12)?1u:0u;char name[3]={'A',(char)('A'+((b+14)&15u)),0};req((vfs_hash(name,2)&15)==(int)b);vfs_dirent*extra[16]={};unsigned k=0;
  for(;k<num-old;++k){bool empty=n->hash[b]==0;int before=kind(n,b);extra[k]=add_leaf(n,name,(int)((i+k*7u)%5u));moved(n,b,before,empty);}
  vfs_dirent**list=n->hash[b];unsigned pos=0;req(list!=0);if(old)req(list[pos++]==(b==14?dot:up));for(int order=4;order>=0;--order)for(unsigned q=k;q>0;--q)if((int)((i+(q-1)*7u)%5u)==order)req(list[pos++]==extra[q-1]);req(pos==num&&!list[pos]);++r.entry_checks;}
 unsigned len=0;for(unsigned b=0;b<16;++b)if(target[b]){unsigned special=b==14?1u:b==12?2u:0u;if(special){for(unsigned q=0;q<special;++q)expected[i][len++]='.';expected[i][len++]=0;}if(target[b]>(special?1u:0u)){expected[i][len++]='A';expected[i][len++]=(unsigned char)('A'+((b+14)&15u));expected[i][len++]=0;}}req(len>0&&len<64);expected_len[i]=(unsigned char)len;
 unsigned occupied=0;
#if defined(DUKEMP_XBOX_VFS_INLINE_Q4)
 unsigned mask=0;req(port_xbox_vfs_inline_scan(n,mask));for(unsigned k=0;k<4;++k)if(mask&(1u<<k))++occupied;
#endif
 ++r.inline_hist[occupied];r.inline_slots+=occupied;r.external_lists+=bins-occupied;return n;}
static void prune(vfs_inode*n,bool retained){n->links=0;vfs_prune(n,0);req(n->refs==(retained?2:1));for(int j=0;j<16;++j)req(!n->hash[j]||!n->hash[j][0]);}
int main(){leaf_ops.release=leaf_release;
#if defined(DUKEMP_XBOX_VFS_INLINE_Q4)
 r.inline_enabled=1;
#endif
 r.skew=DUKEMP_INLINE_SKEW;
 vfs_inode*extra=vfs_new_inode();req(extra);vfs_make_dir(extra);req(port_xbox_vfs_dir_storage_kind(extra)==1);extra->links=1;vfs_dirent*up=vfs_new_dirent("..",2);up->inode=extra;up->order=0x7fff;vfs_add_dirent(extra,up);++extra->refs;for(unsigned j=0;j<5;++j)add_leaf(extra,"a",j);req(kind(extra,1)==-1);prune(extra,false);extra->ops->release(extra);req(!live_owners&&!live_usable);sample(r.before);
 uint32_t ac=r.owners_alloc,fc=r.owners_free,leaves=r.leaf_released;
 for(unsigned i=0;i<N;++i){vfs_inode*n=populate(i);nodes[i]=n;++r.created;vfs_file*f=n->ops->open(n,_O_RDONLY,0);req(!VFS_IS_ERR(f));readback(f,i);if(i%3==0){files[i]=f;++r.retained;}else req(!n->ops->close(f));}sample(r.full);
 for(unsigned i=0;i<N;++i){vfs_inode*n=nodes[i];prune(n,files[i]!=0);req(vfs_put_inode(n,1)==(files[i]?1:0));if(!files[i]){nodes[i]=0;++r.released;}}sample(r.retained_sample);
 for(unsigned i=0;i<N;i+=3){vfs_file*f=files[i];req(f&&f->inode==nodes[i]&&nodes[i]->refs==1);readback(f,i);req(!nodes[i]->ops->close(f));files[i]=0;nodes[i]=0;++r.released;}
 req(r.created==N&&r.released==N&&r.retained==1098&&r.readbacks==4391&&r.leaf_released-leaves==16873&&r.buckets==15561&&r.entries==23459&&r.entry_checks==15561&&r.inline_slots+r.external_lists==15561&&r.owners_alloc-ac==r.owners_free-fc&&!live_usable&&!live_owners);
#if defined(DUKEMP_XBOX_VFS_INLINE_Q4)
#if DUKEMP_INLINE_SKEW
 req(r.inline_slots==7789&&r.inline_births==8113&&r.inline_migrations==324&&r.inline_hist[0]==20&&r.inline_hist[1]==0&&r.inline_hist[2]==2651&&r.inline_hist[3]==1&&r.inline_hist[4]==621);
#else
 req(r.inline_slots==12913&&r.inline_births==13237&&r.inline_migrations==324&&r.inline_hist[0]==64&&r.inline_hist[1]==1&&r.inline_hist[2]==0&&r.inline_hist[3]==0&&r.inline_hist[4]==3228);
#endif
#else
 req(r.inline_slots==0&&r.inline_births==0&&r.inline_migrations==0&&r.inline_hist[0]==3293);
#endif
 sample(r.closed);r.trim=dlmalloc_trim(0);sample(r.trimmed);req(r.trim<=1&&r.trimmed.footprint<=r.closed.footprint);finish();}
