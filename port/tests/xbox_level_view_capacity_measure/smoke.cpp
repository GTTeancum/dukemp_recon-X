#include <stdlib.h>
#include <malloc.h>
#include <stdio.h>
#include <assert.h>
static unsigned checks,queries;
static unsigned long owner_tid=28;
extern "C" unsigned long GetCurrentThreadId(void){return owner_tid;}
size_t port_block_size(void*p){++queries;return malloc_usable_size(p);}
#define CHECK(x) do{++checks;assert(x);}while(0)
#include "xbox_level_view_capacity_measure.inc"

struct test_view {void*v,*s;uint32_t q[LVC_N];};
static test_view open_view(unsigned sectors,int used,int room){
    test_view t={};size_t mr=36u+24u*sectors,sr=80u*(unsigned)room;
    t.v=calloc(1,mr);t.s=sr?malloc(sr):0;
    CHECK(t.v&&(!sr||t.s));
    t.q[LVC_VIEWS]=1;t.q[LVC_ARRAYS]=!!t.s;t.q[LVC_SECTORS]=sectors;
    t.q[LVC_USED]=(uint32_t)used;t.q[LVC_ROOM]=(uint32_t)room;
    t.q[LVC_META_REQ]=(uint32_t)mr;t.q[LVC_META_USE]=(uint32_t)malloc_usable_size(t.v);
    t.q[LVC_SPHERE_REQ]=(uint32_t)sr;t.q[LVC_SPHERE_USE]=t.s?(uint32_t)malloc_usable_size(t.s):0;
    const uint32_t before=duke_xbox_level_view_capacity_receipt.sequence;
    lvc_new(t.v,t.s,sectors,used,room);
    CHECK(duke_xbox_level_view_capacity_receipt.sequence==before+2u);
    return t;
}
static void close_view(test_view&t){
    uint32_t seq=duke_xbox_level_view_capacity_receipt.sequence;
    uint32_t token=lvc_before_drop(t.v,t.s);CHECK(token&&lvc_pending==token);
    CHECK(duke_xbox_level_view_capacity_receipt.sequence==seq);
    free(t.s);free(t.v);t.s=t.v=0;
    lvc_drop_done(token);
    CHECK(!lvc_pending&&duke_xbox_level_view_capacity_receipt.sequence==seq+2u);
}
static void verify(const test_view*t,unsigned n,unsigned creates,unsigned drops){
    const volatile lvc_receipt_t&r=duke_xbox_level_view_capacity_receipt;
    CHECK(r.status==1&&!r.invalid&&r.owner_thread==28&&r.events==creates+drops&&r.created==creates&&r.dropped==drops&&r.sequence==2*r.events);
    CHECK(lvc_valid(r));
    uint32_t q[LVC_N]={};
    for(unsigned j=0;j<n;++j)for(unsigned k=0;k<LVC_N;++k)q[k]+=t[j].q[k];
    for(unsigned k=0;k<LVC_N;++k){CHECK(r.live[k]==q[k]);CHECK(r.peak[k]>=q[k]);}
}
int main(){
    test_view a[3];
    a[0]=open_view(3,7,8);
    verify(a,1,1,0);
    a[1]=open_view(0,0,0);
    verify(a,2,2,0);
    a[2]=open_view(8,20,40);
    verify(a,3,3,0);
    CHECK(duke_xbox_level_view_capacity_receipt.peak_slack==1680u);
    close_view(a[1]);a[1]=a[2];
    verify(a,2,3,1);
    close_view(a[0]);a[0]=a[1];
    verify(a,1,3,2);
    close_view(a[0]);verify(a,0,3,3);
    a[0]=open_view(1,1,2);verify(a,1,4,3);
    close_view(a[0]);verify(a,0,4,4);
    CHECK(queries==14u);CHECK(lvc_valid(duke_xbox_level_view_capacity_receipt));
    printf("PASS %u checks, 4 completed builds/drops, %u own-base usable queries, no live bytes\n",checks,queries);
}
