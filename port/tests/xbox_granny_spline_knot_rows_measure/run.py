"""Positive synthetic compact knot owner cohorts."""
import pathlib,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
block=(r/'port/include/xbox_granny_spline_knot_rows_measure.inc').read_text().replace('#include "port.h"\n','')
pre=r'''
#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_GRANNY_SPLINE_KNOT_ROWS_MEASURE 1
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <malloc.h>
#include "granny/array.h"
static unsigned checks,values,cases;
static uint32_t actual_arrays;
static uint64_t actual_usable;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u case%u\n",checks,cases);abort();}}
static size_t port_block_size(void*p){return p?malloc_usable_size(p):0;}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
void *operator new(size_t n){void*p=malloc(n?n:1);if(!p)abort();return p;}
void *operator new[](size_t n){void*p=malloc(n?n:1);if(!p)abort();++actual_arrays;actual_usable+=malloc_usable_size(p);return p;}
void operator delete(void*p){free(p);}
void operator delete[](void*p){if(p){uint64_t u=malloc_usable_size(p);ck(actual_arrays&&actual_usable>=u);--actual_arrays;actual_usable-=u;}free(p);}
void MemoryCopy(void*d,const void*s,uint32 n){if(n)memcpy(d,s,n);}
void MemorySet(void*d,uint8 b,uint32 n){if(n)memset(d,b,n);}
'''
suf=r'''
static uint32_t totals[3][SK_NUM],created,destroyed,eligible;
static uint32_t bits(float f){uint32_t u;memcpy(&u,&f,4);return u;}
static float frombits(uint32_t u){float f;memcpy(&f,&u,4);return f;}
static void inspect(unsigned kind){
 volatile granny_spline_knot_receipt_t&r=duke_granny_spline_knot_receipt;
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x4e4b5347u&&r.magic[2]==0x314c4758u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==192&&r.sequence==2*(created+destroyed)&&r.events==created+destroyed&&!r.invalid);
 ck(r.status==(created?1u:0u)&&r.owner_thread==(created?28u:0u)&&!spline_knot_busy);
 ck(r.constructed==created&&r.destroy_started==destroyed&&r.kind==kind&&r.eligible_motions==eligible);
 ck(!r.total[0][SK_UNUSED]&&!r.total[0][SK_DUPLICATE]);
 for(unsigned c=0;c<3;++c){
  ck(r.total[c][SK_SELECTED]+r.total[c][SK_UNUSED]==r.total[c][SK_PRESENT]);
  ck(r.total[c][SK_DUPLICATE]<=r.total[c][SK_SELECTED]);
  ck(r.total[c][SK_UNUSED_USABLE]+r.total[c][SK_DUPLICATE_USABLE]<=r.total[c][SK_USABLE]);
  for(unsigned j=0;j<SK_NUM;++j)ck(r.total[c][j]==totals[c][j]);
 }
}
struct knot_fixture {
 array<float> k[3]; unsigned n[3],tag[3],pi,ri,si;
 static float raw(unsigned t,unsigned i,unsigned count){
  if(!i&&t==3)return frombits(0x80000000u);
  if(i==count-1&&t==1)return float(i)+0.75f;
  if(t==2)return float(i)+0.125f;
  return float(i);
 }
 void init(unsigned row){
  if(!n[row])return;
  array<float>&a=k[row];a.Allocate(n[row]+3);
  for(unsigned i=0;i<n[row];++i)a[i+3]=raw(tag[row],i,n[row]);
  for(int j=2;j>=0;--j)a[j]=a[j+1]-1.0f;
 }
 void verify(){
  for(unsigned row=0;row<3;++row){
   ck(k[row].GetCount()==(n[row]?n[row]+3:0));
   if(n[row]){
    float head=raw(tag[row],0,n[row]);
    for(int i=2;i>=0;--i){head-=1.0f;ck(bits(k[row][i])==bits(head));++values;}
    for(unsigned j=0;j<n[row];++j){ck(bits(k[row][j+3])==bits(raw(tag[row],j,n[row])));++values;}
   }
  }
 }
 knot_fixture(unsigned mode,unsigned p,unsigned r,unsigned s):pi(p),ri(r),si(s){
  const unsigned lengths[11][3]={{0,0,0},{4,4,4},{4,4,4},{4,4,4},{4,4,4},{4,4,4},{4,3,4},{4,4,4},{0,7,7},{1,1,0},{7,3,7}};
  const unsigned tags[11][3]={{0,0,0},{0,0,0},{0,1,2},{0,0,2},{0,1,1},{0,1,0},{0,0,0},{0,3,0},{0,2,2},{0,2,0},{2,0,2}};
  for(unsigned row=0;row<3;++row){n[row]=lengths[mode][row];tag[row]=tags[mode][row];init(row);}
  bool used[3]={true,false,false};used[pi]=used[ri]=used[si]=true;
  bool live[3]={false,false,false},drop=false;
  for(unsigned row=0;row<3;++row)if(n[row]){
   uint32_t *m=totals[row];uint32_t requested=(n[row]+3)*4,usable=(uint32_t)malloc_usable_size(k[row].Begin());
   ++m[SK_PRESENT];m[SK_REQUESTED]+=requested;m[SK_USABLE]+=usable;m[SK_LOGICAL]+=n[row];
   if(!used[row]){++m[SK_UNUSED];m[SK_UNUSED_REQUESTED]+=requested;m[SK_UNUSED_USABLE]+=usable;drop=true;continue;}
   ++m[SK_SELECTED];live[row]=true;
   for(unsigned i=0;i<row;++i)if(live[i]&&n[i]==n[row]&&tag[i]==tag[row]){
    live[row]=false;++m[SK_DUPLICATE];m[SK_DUPLICATE_REQUESTED]+=requested;m[SK_DUPLICATE_USABLE]+=usable;drop=true;break;
   }
  }
  if(drop)++eligible;
  note_spline_knot_rows(true,k,pi,ri,si,28);++created;inspect(1);verify();
 }
 ~knot_fixture(){verify();note_spline_knot_rows(false,k,pi,ri,si,28);++destroyed;inspect(2);}
};
int main(){
 inspect(0);ck(!actual_arrays&&!actual_usable);
 for(unsigned m=0;m<11;++m)for(unsigned p=0;p<3;++p)for(unsigned r=0;r<3;++r)for(unsigned s=0;s<3;++s){
  {knot_fixture f(m,p,r,s);f.verify();}
  ck(!actual_arrays&&!actual_usable);++cases;
 }
 ck(cases==297&&created==cases&&destroyed==cases&&eligible>0);
 printf("PASS %u checks %u cohorts %u exact numeric values %u eligible\n",checks,cases,values,eligible);
 for(unsigned row=0;row<3;++row)printf("row%u: unused %u req %u usable %u duplicate %u req %u usable %u\n",row,totals[row][SK_UNUSED],totals[row][SK_UNUSED_REQUESTED],totals[row][SK_UNUSED_USABLE],totals[row][SK_DUPLICATE],totals[row][SK_DUPLICATE_REQUESTED],totals[row][SK_DUPLICATE_USABLE]);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as t:
    d=pathlib.Path(t);f=d/'fixture.cpp';f.write_text(pre+block+suf)
    for opt in ('-O0','-O2','-Os'):
        out=d/'fixture'
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++',opt,'-std=gnu++98','-fms-extensions','-Wall','-Wextra','-Wno-delete-incomplete','-Wno-missing-exception-spec','-Wno-missing-field-initializers','-fno-strict-aliasing','-I'+str(r/'src'),'-I'+str(r/'port/include'),str(f),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
