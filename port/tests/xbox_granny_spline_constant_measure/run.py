"""Positive synthetic constructor cohorts, actual array-owner usable sizes."""
import pathlib,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
block=(r/'port/include/xbox_granny_spline_constant_measure.inc').read_text().replace('#include "port.h"\n','')
pre=r'''
#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_GRANNY_SPLINE_CONSTANT_MEASURE 1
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
static uint32_t totals[3][SC_NUM],created,destroyed;
static uint32_t bits(float f){uint32_t u;memcpy(&u,&f,4);return u;}
static float frombits(uint32_t u){float f;memcpy(&f,&u,4);return f;}
static void inspect(unsigned kind){
 volatile granny_spline_constant_receipt_t&r=duke_granny_spline_constant_receipt;
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x43534347u&&r.magic[2]==0x314c4358u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==192&&r.sequence==2*(created+destroyed)&&r.events==created+destroyed&&!r.invalid);
 ck(r.status==(created?1u:0u)&&r.owner_thread==(created?28u:0u)&&r.stage==(created?spline_stage:0u)&&!spline_constant_busy);
 ck(r.constructed==created&&r.destroy_started==destroyed&&r.kind==kind);
 for(unsigned c=0;c<3;++c){
  ck(r.total[c][SC_ARRAYS]+r.total[c][SC_EMPTY]==created);
  ck(r.total[c][SC_SINGLE]+r.total[c][SC_CONST_ARRAYS]<=r.total[c][SC_ARRAYS]);
  ck(r.total[c][SC_CONST_ROWS]>=2*r.total[c][SC_CONST_ARRAYS]);
  ck(r.total[c][SC_LOGICAL_SAVE]<=r.total[c][SC_CONST_REQUESTED]);
  for(unsigned j=0;j<SC_NUM;++j)ck(r.total[c][j]==totals[c][j]);
 }
}
struct motion_fixture{
 array<float> k[3],p,r,s;
 unsigned row[3],pi,ri,si,seed;
 static uint32_t value(unsigned mode,unsigned variant,unsigned j,unsigned n,unsigned d){
  // All values finite. One class differs only by the sign of zero.
  uint32_t u=0x3f000000u+0x1300u*variant+13u*d;
  if(mode==1)u=d==0?0x80000000u:u;
  if(mode==2&&j==n-1&&d==0)u+=0x400u;
  if(mode==3&&d==0)u=j==n-1?0x80000000u:0u;
  if(mode==4&&j==1&&d==0)u+=0x400u;
  return u;
 }
 void init(array<float>&a,unsigned n,unsigned w,unsigned pad,unsigned c){
  uint32_t *m=totals[c];
  if(!n){++m[SC_EMPTY];return;}
  const unsigned mode=(seed+c*3)%5;
  a.Allocate((n+pad)*w);ck(a.Begin()!=0);
  for(unsigned j=0;j<n+pad;++j){
   const unsigned z=pad?(j<3?0:(j>=n+3?n-1:j-3)):j;
   for(unsigned d=0;d<w;++d)a[j*w+d]=frombits(value(mode,seed%13,z,n,d));
  }
  ++m[SC_ARRAYS];m[SC_ROWS]+=n;m[SC_REQUESTED]+=a.GetCount()*4;m[SC_USABLE]+=(uint32_t)malloc_usable_size(a.Begin());
  if(n==1)++m[SC_SINGLE];
  else if(mode<=1){
   ++m[SC_CONST_ARRAYS];m[SC_CONST_ROWS]+=n;m[SC_CONST_REQUESTED]+=a.GetCount()*4;
   m[SC_CONST_USABLE]+=(uint32_t)malloc_usable_size(a.Begin());m[SC_LOGICAL_SAVE]+=(n-1)*w*4;
  }
 }
 void verify_values(const array<float>&a,unsigned n,unsigned w,unsigned pad,unsigned c){
  ck(a.GetCount()==(n?(n+pad)*w:0));
  const unsigned mode=(seed+c*3)%5;
  for(unsigned j=0;j<(n?n+pad:0);++j){
   const unsigned z=pad?(j<3?0:(j>=n+3?n-1:j-3)):j;
   for(unsigned d=0;d<w;++d){ck(bits(a[j*w+d])==value(mode,seed%13,z,n,d));++values;}
  }
 }
 motion_fixture(unsigned z,unsigned variant):seed(z*3+variant){
  for(unsigned j=0;j<3;++j){
   row[j]=(seed*7+j*11)%19;
   if(seed%11==0)row[j]=1;if(seed%29==0)row[j]=0;
   if(row[j]){k[j].Allocate(row[j]+3);for(unsigned d=0;d<row[j]+3;++d)k[j][d]=float(d)-2.75f;}
  }
  pi=seed%3;ri=(seed+1+variant)%3;si=(seed+2*(variant%2))%3;
  init(p,row[pi],3,0,0);init(r,row[ri],4,spline_rotation_padding,1);init(s,row[si],9,0,2);
  note_spline_constant(true,k,p,r,s,pi,ri,si,28);++created;inspect(1);verify();
 }
 void verify(){
  for(unsigned j=0;j<3;++j){ck(k[j].GetCount()==(row[j]?row[j]+3:0));for(unsigned d=0;d<k[j].GetCount();++d){ck(k[j][d]==float(d)-2.75f);++values;}}
  verify_values(p,row[pi],3,0,0);verify_values(r,row[ri],4,spline_rotation_padding,1);verify_values(s,row[si],9,0,2);
 }
 ~motion_fixture(){verify();note_spline_constant(false,k,p,r,s,pi,ri,si,28);++destroyed;inspect(2);}
};
int main(){
 inspect(0);ck(!actual_arrays&&!actual_usable);
 for(unsigned seed=0;seed<256;++seed){
  {motion_fixture a(seed,0);a.verify();{motion_fixture b(seed,1),c(seed,2);a.verify();b.verify();c.verify();}a.verify();}
  ck(!actual_arrays&&!actual_usable);++cases;
 }
 ck(cases==256&&created==768&&destroyed==created);
 printf("PASS %u checks %u cohorts %u exact numeric values %u constructor/destructor pairs stage%u\n",checks,cases,values,created,spline_stage);
 for(unsigned c=0;c<3;++c)printf("channel%u: constant arrays %u rows %u req %u usable %u logical reduction %u\n",c,totals[c][SC_CONST_ARRAYS],totals[c][SC_CONST_ROWS],totals[c][SC_CONST_REQUESTED],totals[c][SC_CONST_USABLE],totals[c][SC_LOGICAL_SAVE]);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as t:
    d=pathlib.Path(t);f=d/'fixture.cpp';f.write_text(pre+block+suf)
    for ro in (0,1):
        for opt in ('-O0','-O2','-Os'):
            out=d/'fixture'
            subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++',opt,'-std=gnu++98','-fms-extensions','-Wall','-Wextra','-Werror','-Wno-delete-incomplete','-Wno-missing-exception-spec','-Wno-missing-field-initializers','-fno-strict-aliasing','-DDUKEMP_XBOX_GRANNY_SPLINE_COMPACT_ROTATIONS='+str(ro),'-I'+str(r/'src'),'-I'+str(r/'port/include'),str(f),'-o',str(out)],check=True)
            subprocess.run([str(out)],check=True)
