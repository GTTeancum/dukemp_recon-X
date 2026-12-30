#include <stdint.h>
#include <string.h>
#include <stdio.h>
#ifdef DUKEMP_XBOX
#include <windows.h>
#endif
#include "p3/p3_memory.h"
#include "prism3d/mem_inl.h"
#ifndef TEST_FIXED
#error explicit A/B
#endif
static_assert(TEST_FIXED==0||TEST_FIXED==1,"A/B");
static_assert(CI_HWLRU==0x100,"source flag");
#ifdef DUKEMP_XBOX
static_assert(sizeof(void*)==4&&sizeof(c_item_t)==0x98,"source layout");
#endif
memory_manager::memory_manager() {} // synthetic fixture owner only
memory_manager::~memory_manager() {}
struct receipt_t {uint32_t magic,version,size,status,checks,fail,cases,head_defects,model_fixed;};
extern "C" {alignas(16) volatile receipt_t duke_hwlru_fixture={0x48524c44,1,sizeof(receipt_t),0,0,0,0,0,TEST_FIXED};}
static volatile receipt_t &r=duke_hwlru_fixture;
static void ck(bool z){++r.checks;if(!z)++r.fail;}
static void test(unsigned n,unsigned k){
    memory_manager m; memory_manager::hw_type_data t0={},t1={};
    memory_manager::hw_type_data *types[2]={&t0,&t1};m.hw_types=types;m.num_hwtypes=2;
    c_item_ops ops={};ops.hw_type=1; c_item_t items[16],expected[16],unrelated={}; unsigned token[16]={};
    memset(items,0,sizeof(items));
    t0.lru.first=t0.lru.last=&unrelated;t0.refs=17;t1.refs=23;
    for(unsigned i=0;i<n;i++){
      c_item_t &p=items[i];p.manager=&m;p.ci_ops=&ops;p.flags=CI_HWLRU|CI_HW|CI_MEM|CI_USED|((i&1)?CI_MLRU:0);p.index=i;p.atime=(unsigned short)(42+i);p.refs=9+i;p.hw_refs=3+i;p.fixed=i;p.locked=2*i;p.size=71+i;p.prio=(short)i;p.name_hash=(unsigned short)(0x400+i);p.mem_data=&token[i];p.hw_data=&token[i];p.user_p=&token[0];p.group.prev=p.group.next=&unrelated;p.m_lru.prev=p.m_lru.next=&unrelated;
      p.hw_lru.prev=i?&items[i-1]:0;p.hw_lru.next=i+1<n?&items[i+1]:0;
    }
    t1.lru.first=&items[0];t1.lru.last=&items[n-1];
    memcpy(expected,items,sizeof(items));
    c_item_t *prev=k?&items[k-1]:0,*next=k+1<n?&items[k+1]:0;
    c_item_t *head=k?&items[0]:next,*tail=k+1==n?prev:&items[n-1];
    expected[k].flags&=~CI_HWLRU;
    if(prev)expected[k-1].hw_lru.next=next;
    if(next)expected[k+1].hw_lru.prev=prev;
    items[k].hwlru_remove();
    // Strict independent list model, and isolate the original one-link defect.
    bool defect=!k&&n>1&&items[1].hw_lru.prev==&items[0];
    ck(defect==(!TEST_FIXED&&!k&&n>1));if(defect)++r.head_defects;
    if(defect)expected[1].hw_lru.prev=&items[0]; // exact original baseline defect, never continue into stale pointer
    ck(memcmp(expected,items,sizeof(items))==0);
    ck(t1.lru.first==head&&t1.lru.last==tail&&t1.refs==23);
    ck(t0.lru.first==&unrelated&&t0.lru.last==&unrelated&&t0.refs==17&&m.hw_types==types&&m.num_hwtypes==2);
    unsigned visited=0; c_item_t *p=head;
    for(unsigned i=0;i<n;i++){if(i==k)continue;ck(p==&items[i]);if(p!=&items[i])break;p=p->hw_lru.next;++visited;}
    ck(!p&&visited==n-1);
    if(!defect){visited=0;p=tail;for(unsigned j=n;j>0;j--){unsigned i=j-1;if(i==k)continue;ck(p==&items[i]);if(p!=&items[i])break;p=p->hw_lru.prev;++visited;}ck(!p&&visited==n-1);}
    ++r.cases;
}
int main(){for(unsigned n=1;n<=16;n++)for(unsigned k=0;k<n;k++)test(n,k);ck(r.cases==136&&r.head_defects==(TEST_FIXED?0u:15u));__atomic_thread_fence(__ATOMIC_SEQ_CST);r.status=r.fail?2:1;
#ifdef DUKEMP_XBOX
  for(;;)Sleep(1000);
#else
  printf("hwlru %s checks %u cases %u defects %u failures %u\n",TEST_FIXED?"fixed":"baseline",(unsigned)r.checks,(unsigned)r.cases,(unsigned)r.head_defects,(unsigned)r.fail);return r.fail?1:0;
#endif
}
