"""Numeric original array owner fixture; synthetic shapes, no motion data."""
import pathlib,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
block=(r/'port/include/xbox_granny_spline_padding_measure.inc').read_text().replace('#include "port.h"\n','')
pre=r'''
#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_GRANNY_SPLINE_PADDING_MEASURE 1
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <malloc.h>
#include "granny/array.h"
static unsigned checks,contents,cases;
static uint32_t actual_arrays;
static uint64_t actual_usable,actual_allocated,actual_freed;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD spline owner %u case%u\n",checks,cases);abort();}}
static size_t port_block_size(void*p){return p?malloc_usable_size(p):0;}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
void *operator new(size_t n){void*p=malloc(n?n:1);if(!p)abort();return p;}
void *operator new[](size_t n){
 void*p=malloc(n?n:1);if(!p)abort();
 uint64_t u=malloc_usable_size(p);++actual_arrays;actual_usable+=u;actual_allocated+=u;
 return p;
}
void operator delete(void*p){free(p);}
void operator delete[](void*p){
 if(p){uint64_t u=malloc_usable_size(p);ck(actual_arrays&&actual_usable>=u);--actual_arrays;actual_usable-=u;actual_freed+=u;}
 free(p);
}
void MemoryCopy(void*d,const void*s,uint32 n){if(n)__builtin_memcpy(d,s,n);}
void MemorySet(void*d,uint8 b,uint32 n){if(n)__builtin_memset(d,b,n);}
'''
suf=r'''
static uint32_t elive[10],epeak[10],elast[10],created,released,live_motions,peak_motions;
static uint64_t alloc_expected,free_expected;
static uint64_t join(uint32_t lo,uint32_t hi){return ((uint64_t)hi<<32)|lo;}
static void inspect(unsigned kind){
 volatile granny_spline_padding_receipt_t&r=duke_granny_spline_padding_receipt;
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x4c505347u&&r.magic[2]==0x314c4758u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==200&&r.sequence==2*(created+released)&&r.events==created+released&&!r.invalid);
 ck(r.status==(created?1u:0u)&&r.owner_thread==(created?28u:0u)&&!granny_spline_padding_busy);
 ck(r.created==created&&r.released==released&&r.live_motions==live_motions&&r.peak_motions==peak_motions&&r.kind==kind);
 for(unsigned j=0;j<10;++j){ck(r.live[j]==elive[j]);ck(r.peak[j]==epeak[j]);ck(r.last[j]==elast[j]);}
 ck(join(r.allocated_lo,r.allocated_hi)==alloc_expected&&join(r.released_lo,r.released_hi)==free_expected);
 ck(alloc_expected-free_expected==elive[SPL_USABLE]);
}
static void after_free(){
 ck(actual_arrays==elive[SPL_ARRAYS]&&actual_usable==elive[SPL_USABLE]);
 ck(actual_allocated==alloc_expected&&actual_freed==free_expected);
}
static void model_event(bool create,const uint32_t *m){
 if(create){++created;++live_motions;if(live_motions>peak_motions)peak_motions=live_motions;alloc_expected+=m[2];}
 else{ck(live_motions>0);++released;--live_motions;free_expected+=m[2];}
 for(unsigned j=0;j<10;++j){
  elast[j]=m[j];
  if(create){elive[j]+=m[j];if(elive[j]>epeak[j])epeak[j]=elive[j];}
  else{ck(elive[j]>=m[j]);elive[j]-=m[j];}
 }
}
struct motion_fixture {
 array<real32> k[3],p,r,s;uint32_t row[3],pi,ri,si,m[10],seed;
 static real32 value(uint32_t sd,uint32_t kind,uint32_t index){return (real32)((sd*17u+kind*37u+index*13u)%1021u)*0.125f;}
 void array_init(array<real32>&a,uint32_t n,uint32_t w,uint32_t kind){
  if(n){
   const uint32_t count=(n+5)*w;a.Allocate(count);ck(a.Begin()!=0);
   for(uint32_t j=0;j<count;++j)a[j]=value(seed,kind,j);
   ++m[0];m[1]+=count*4;m[2]+=(uint32_t)malloc_usable_size(a.Begin());m[3]+=5*w*4;++m[kind];
   if(n==1){++m[4];m[5]+=5*w*4;}
  }
 }
 void check_array(const array<real32>&a,uint32_t n,uint32_t w,uint32_t kind){
  ck(a.GetCount()==(n?(n+5)*w:0));
  for(uint32_t j=0;j<a.GetCount();++j){ck(a[j]==value(seed,kind,j));++contents;}
 }
 motion_fixture(unsigned z,unsigned variant):seed(z*3+variant){
  for(unsigned j=0;j<10;++j)m[j]=0;
  for(unsigned j=0;j<3;++j){
   row[j]=(seed*7+j*11)%19;
   if(seed%11==0)row[j]=1;
   if(seed%29==0)row[j]=0;
   array_init(k[j],row[j],1,6);
  }
  pi=seed%3;ri=(seed+1+variant)%3;si=(seed+2*(variant%2))%3;
  array_init(p,row[pi],3,7);array_init(r,row[ri],4,8);array_init(s,row[si],9,9);
  note_spline_padding(true,k,p,r,s,pi,ri,si,28);
  model_event(true,m);inspect(1);after_free();
 }
 void verify(){
  for(unsigned j=0;j<3;++j)check_array(k[j],row[j],1,6);
  check_array(p,row[pi],3,7);check_array(r,row[ri],4,8);check_array(s,row[si],9,9);
 }
 ~motion_fixture(){
  verify();note_spline_padding(false,k,p,r,s,pi,ri,si,28);model_event(false,m);inspect(2);
 }
};
int main(){
 inspect(0);after_free();
 for(unsigned seed=0;seed<256;++seed){
  { motion_fixture a(seed,0);a.verify();
    {motion_fixture b(seed,1),c(seed,2);a.verify();b.verify();c.verify();}
    after_free();a.verify();
  }
  after_free();ck(!live_motions&&!actual_arrays&&!actual_usable);
  ++cases;
 }
 ck(cases==256&&created==768&&released==created);
 printf("PASS %u checks %u cohorts %u exact float values %u motions\n",checks,cases,contents,created);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as t:
    d=pathlib.Path(t);f=d/'spline.cpp';f.write_text(pre+block+suf)
    for opt in ('-O0','-O2','-Os'):
        out=d/'fixture'
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++',opt,'-std=gnu++98','-fms-extensions','-Wall','-Wextra','-Werror','-Wno-delete-incomplete','-Wno-missing-exception-spec','-Wno-missing-field-initializers','-fno-strict-aliasing','-I'+str(r/'src'),'-I'+str(r/'port/include'),str(f),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
