#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include "prism3d/vfs.h"
extern "C" size_t dlmalloc_footprint(void);
extern "C" size_t dlmalloc_usable_size(void*);
extern "C" int dlmalloc_trim(size_t);
#ifndef DUKEMP_VFS_BUCKET_QUANTUM
#error explicit A/B quantum
#endif
static_assert(DUKEMP_VFS_BUCKET_QUANTUM==4||DUKEMP_VFS_BUCKET_QUANTUM==8||DUKEMP_VFS_BUCKET_QUANTUM==16,"A/B only");
static_assert(sizeof(void*)==4&&offsetof(vfs_dirent,name)==16,"actual source layout");
enum { N=15561, Q=DUKEMP_VFS_BUCKET_QUANTUM };
struct sample_t{uint32_t footprint,pages;};
struct receipt_t{uint32_t magic,version,size,status,checks,failed,q,buckets,slots,requested,bucket_usable,entry_usable,full_entry_usable,
    entries_alloc,entries_free,lists_alloc,lists_free,reallocs,verifies,trim;sample_t before,full,reuse,closed,trimmed;};
extern "C"{alignas(16) volatile receipt_t duke_bucket_growth_fixture={0x47564244,1,sizeof(receipt_t),0,0,0,Q,0,0,0,0,0,0,0,0,0,0,0,0,0,{0,0},{0,0},{0,0},{0,0},{0,0}};}
static volatile receipt_t&r=duke_bucket_growth_fixture;
static vfs_dirent **lists[N];
static uint32_t masks[N];
static void finish(){__atomic_thread_fence(__ATOMIC_SEQ_CST);r.status=r.failed?2:1;for(;;)Sleep(1000);}
static void req(bool x){++r.checks;if(!x){++r.failed;finish();}}
static void sample(volatile sample_t&s){MM_STATISTICS m;memset(&m,0,sizeof(m));m.Length=sizeof(m);req(NT_SUCCESS(MmQueryStatistics(&m)));s.footprint=(uint32_t)dlmalloc_footprint();s.pages=m.AvailablePages;}
static unsigned slots_for(unsigned i){return i<157?17u:i<324?9u:i<4698?3u:2u;}
static unsigned name_rank(unsigned j){return j%4<2?0u:j%4==2?1u:2u;}
static int order_for(unsigned i,unsigned j){return (int)((i+j*7u)%5u);}
static int compare_names(const vfs_dirent *a,const vfs_dirent *b){
    int n=memcmp(a->name,b->name,a->length<b->length?a->length:b->length);
    if(n)return n;if(a->length>b->length)return 1;if(a->length<b->length)return -1;return 0;
}
static vfs_dirent *make_entry(unsigned i,unsigned j){
    unsigned k=name_rank(j),len=k==1?2u:1u;
    vfs_dirent*e=(vfs_dirent*)malloc(offsetof(vfs_dirent,name)+len);req(e&&((uintptr_t)e&15u)==0);
    e->inode=0;e->order=order_for(i,j);e->length=(int)len;e->hash=(int)j;
    e->name[0]=k==2?'b':'a';if(len==2)memcpy(e->name,"aa",2);
    ++r.entries_alloc;r.entry_usable+=(uint32_t)dlmalloc_usable_size(e);return e;
}
static void free_entry(vfs_dirent*e){r.entry_usable-=(uint32_t)dlmalloc_usable_size(e);free(e);++r.entries_free;}
static void add(unsigned i,unsigned j){
    vfs_dirent*e=make_entry(i,j);vfs_dirent**list=lists[i];int pos=0,count=0;
    // Original sorted insertion and count incl terminator; only quantum is A/B.
    if(list){while(list[pos]){int c=compare_names(list[pos],e);if(c<0||(c==0&&list[pos]->order>e->order))++pos;else break;}
        count=pos;while(list[count])++count;++count;}
    if(!(count&(Q-1))){
        bool existed=list!=0;
        vfs_dirent**next=(vfs_dirent**)realloc(list,(count+Q)*sizeof(*list));req(next&&((uintptr_t)next&15u)==0);
        if(!existed)++r.lists_alloc;else ++r.reallocs;list=lists[i]=next;if(!count)list[1]=0;
    }
    for(;count>pos;--count)list[count]=list[count-1];list[pos]=e;masks[i]|=1u<<j;
}
static bool earlier(unsigned i,unsigned a,unsigned b){
    unsigned ka=name_rank(a),kb=name_rank(b);if(ka!=kb)return ka<kb;
    int oa=order_for(i,a),ob=order_for(i,b);if(oa!=ob)return oa>ob;
    return a>b; // exact original equal name/order insertion before existing peer
}
static void verify(unsigned i){
    vfs_dirent**list=lists[i];req(list&&dlmalloc_usable_size(list)>=sizeof(*list));
    unsigned cap=(unsigned)(dlmalloc_usable_size(list)/sizeof(*list)),seen=0,prior=0,count=0;bool ended=false;
    for(unsigned j=0;j<cap;++j){vfs_dirent*e=list[j];if(!e){ended=true;break;}
        unsigned id=(unsigned)e->hash;req(id<32&&((masks[i]>>id)&1u)&&!((seen>>id)&1u));
        unsigned k=name_rank(id),len=k==1?2u:1u;req(e->length==(int)len&&e->order==order_for(i,id)&&e->name[0]==(k==2?'b':'a')&&(len==1||e->name[1]=='a'));
        if(count)req(earlier(i,prior,id));prior=id;++count;seen|=1u<<id;
    }
    req(ended&&seen==masks[i]);++r.verifies;
}
static void prune(unsigned i,unsigned keep){
    vfs_dirent**p=lists[i],**d=p;
    for(;*p;++p){vfs_dirent*e=*p;unsigned j=(unsigned)e->hash;if(keep&(1u<<j))*d++=e;else{masks[i]&=~(1u<<j);free_entry(e);}}*d=0;
}
static void remove_one(unsigned i,unsigned id){
    vfs_dirent**p=lists[i];while(*p&&(unsigned)(*p)->hash!=id)++p;req(*p!=0);
    vfs_dirent*e=*p;for(;(*p=p[1])!=0;++p){}
    masks[i]&=~(1u<<id);free_entry(e);
}
int main(){
    sample(r.before);
    unsigned requested=0,used=0;
    for(unsigned i=0;i<N;++i){unsigned s=slots_for(i);
        for(unsigned j=0;j<s-1u;++j){add(i,j);verify(i);}
        requested+=((s+Q-1u)/Q)*Q*4u;used+=s;r.bucket_usable+=(uint32_t)dlmalloc_usable_size(lists[i]);
    }
    r.buckets=N;r.slots=used;r.requested=requested;r.full_entry_usable=r.entry_usable;
    req(used==39020u&&r.entries_alloc==23459u&&r.lists_alloc==N&&requested==(Q==16?1005952u:Q==8?513344u:264368u));sample(r.full);
    for(unsigned i=0;i<N;++i){prune(i,(i&1u)?1u:0u);verify(i);add(i,16);verify(i);remove_one(i,16);verify(i);}
    sample(r.reuse);
    for(unsigned i=0;i<N;++i){prune(i,0);verify(i);req(!masks[i]&&!lists[i][0]);free(lists[i]);lists[i]=0;++r.lists_free;}
    req(!r.entry_usable&&r.entries_alloc==r.entries_free&&r.lists_alloc==r.lists_free);
    req(r.entries_alloc==39020u&&r.lists_alloc==N&&r.verifies==85703u&&r.reallocs==(Q==16?157u:Q==8?481u:962u));sample(r.closed);
    r.trim=(uint32_t)dlmalloc_trim(0);sample(r.trimmed);req(r.trim<=1&&r.trimmed.footprint<=r.closed.footprint);finish();return 0;
}
