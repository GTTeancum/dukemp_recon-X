"""Exact positive value scope equality and synthetic constant fingerprint tests."""
import pathlib,json,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
edits=json.loads((r/'port/xbox_granny_value_scope_measure_overlay.json').read_text())['changes'][0]['edits']
a=edits[0][2];block=a[a.index('#include <stdint.h>'):a.rindex('#endif\n')].replace('#include "port.h"\n','')
a=edits[2][2];probe=a[a.index('#include <stdint.h>'):a.rindex('#endif\n')]
pre=r'''// Positive exact duplicate logical value arrays within one unpublished synthetic controller scope.
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <malloc.h>
#include "granny/array.h"
static uint32_t checks,actual_rows;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u\n",checks);abort();}}
static size_t port_block_size(void*p){return p?malloc_usable_size(p):0;}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
void *operator new(size_t n){void*p=malloc(n?n:1);if(!p)abort();return p;}
void *operator new[](size_t n){void*p=malloc(n?n:1);if(!p)abort();++actual_rows;return p;}
void operator delete(void*p){free(p);}
void operator delete[](void*p){if(p){ck(actual_rows>0);--actual_rows;}free(p);}
void MemoryCopy(void*d,const void*s,uint32 n){if(n)memcpy(d,s,n);}
void MemorySet(void*d,uint8 b,uint32 n){if(n)memset(d,b,n);}
'''
suf=r'''struct pair_t {uint32_t count,tag,c;};static pair_t oracle[VSM_CAPACITY];static unsigned used;
static uint32_t total[3][VSM_NUM],last[3][VSM_NUM],largest[3][VSM_NUM],scopes,values;
struct mf {
 array<float> k[3],v[3];unsigned n[3],tag[3],sel[3];
 static float val(unsigned t,unsigned j){float v=float(t)*0.125f+float(j)*0.25f;if(!j&&t<=1){uint32_t b=t?0x80000000u:0;memcpy(&v,&b,4);}return v;}
 void init(unsigned s,unsigned i,bool near){
  for(unsigned c=0;c<3;++c){n[c]=near?1u+(i+c)%17u:(s+(i/3u)*7u+c*11u)%18u;sel[c]=(s+c)%3;
   if(n[c]){k[c].Allocate(n[c]+3);for(unsigned j=0;j<n[c]+3;++j)k[c][j]=float(j)-3.0f;}
  }
  for(unsigned c=0;c<3;++c){const unsigned w=c==0?3:c==1?4:9;tag[c]=near?2+i*3+c:(s+(i/3u)*3u+c*5u+(i%3u==2u))%23u;
   if(n[sel[c]]){v[c].Allocate(n[sel[c]]*w);for(unsigned j=0;j<v[c].GetCount();++j)v[c][j]=val(tag[c],j);}
  }
 }
 void verify(){for(unsigned c=0;c<3;++c)for(unsigned j=0;j<v[c].GetCount();++j){float f=val(tag[c],j);ck(!memcmp(&f,&v[c][j],4));++values;}}
 ~mf(){value_scope_before_destruct();}
};
static void model(const mf&a,uint32_t out[3][VSM_NUM]){
 for(unsigned c=0;c<3;++c){uint32_t*m=out[c];++m[VSM_MOTIONS];unsigned n=a.v[c].GetCount();
  if(!n)continue;
  unsigned bytes=n*4,usable=(unsigned)malloc_usable_size(const_cast<float*>(a.v[c].Begin()));
  ++m[VSM_ROWS];m[VSM_RECORDS]+=a.n[a.sel[c]];m[VSM_REQUESTED]+=bytes;m[VSM_USABLE]+=usable;
  bool dup=false;
  for(unsigned j=0;j<used;++j)if(oracle[j].c==c&&oracle[j].count==n){
#ifdef FORCE_SCOPE_COLLISIONS
   ++m[VSM_COMPARE];if(oracle[j].tag!=a.tag[c]){++m[VSM_COLLISION];continue;}
#else
   if(oracle[j].tag!=a.tag[c])continue;
   ++m[VSM_COMPARE];
#endif
   dup=true;break;
  }
  if(dup){++m[VSM_DUPLICATE];m[VSM_DUP_REQUESTED]+=bytes;m[VSM_DUP_USABLE]+=usable;}
  else{ck(used<VSM_CAPACITY);pair_t q={n,a.tag[c],c};oracle[used++]=q;++m[VSM_UNIQUE];}
 }
}
static void inspect(){
 volatile granny_value_scope_receipt_t&r=duke_granny_value_scope_receipt;
 ck(r.version==1&&r.size==468&&r.started==scopes&&r.successful==scopes&&!r.active&&!r.failed&&!r.invalid&&!r.outside_ctor&&r.sequence==4*scopes);
 ck(!value_scope_active&&!value_scope_used&&!value_scope_token&&!value_scope_busy);
 for(unsigned i=0;i<VSM_CAPACITY;++i)ck(!value_scope_rows[i].p&&!value_scope_rows[i].count&&!value_scope_rows[i].hash&&!value_scope_rows[i].channel);
 for(unsigned c=0;c<3;++c)for(unsigned j=0;j<VSM_NUM;++j){ck(r.total[c][j]==total[c][j]&&r.last[c][j]==last[c][j]&&r.largest[c][j]==largest[c][j]&&!value_scope_current[c][j]);}
}
static void one(unsigned s,unsigned n,bool near){
 mf a[341];uint32_t out[3][VSM_NUM]={};used=0;bool ok=false;
 {value_scope_probe_t p(ok);ck(p.token!=0);
  for(unsigned i=0;i<n;++i){a[i].init(s,i,near);model(a[i],out);note_value_scope(a[i].k,a[i].v[0],a[i].v[1],a[i].v[2],a[i].sel[0],a[i].sel[1],a[i].sel[2],28);a[i].verify();}
  ok=true;
 }
 for(unsigned c=0;c<3;++c)for(unsigned j=0;j<VSM_NUM;++j){total[c][j]+=out[c][j];last[c][j]=out[c][j];if(out[c][j]>largest[c][j])largest[c][j]=out[c][j];}
 ++scopes;inspect();for(unsigned i=0;i<n;++i)a[i].verify();
}
int main(){
 inspect();
 for(unsigned s=0;s<32;++s){one(s,1+s%23,false);ck(!actual_rows);}
 one(0,341,true);ck(!actual_rows);
 for(unsigned c=0;c<3;++c){ck(total[c][VSM_DUPLICATE]>0&&total[c][VSM_UNIQUE]>0&&total[c][VSM_DUP_REQUESTED]>0&&total[c][VSM_DUP_USABLE]>0);
#ifdef FORCE_SCOPE_COLLISIONS
 ck(total[c][VSM_COLLISION]>0&&total[c][VSM_COMPARE]==total[c][VSM_COLLISION]+total[c][VSM_DUPLICATE]);
#endif
 }
 printf("PASS %u checks %u scopes %u exact values\n",checks,scopes,values);
 for(unsigned c=0;c<3;++c)printf("channel%u motions%u arrays%u records%u unique%u dup%u req%u usable%u dup_req%u dup_usable%u compare%u collision%u\n",c,total[c][VSM_MOTIONS],total[c][VSM_ROWS],total[c][VSM_RECORDS],total[c][VSM_UNIQUE],total[c][VSM_DUPLICATE],total[c][VSM_REQUESTED],total[c][VSM_USABLE],total[c][VSM_DUP_REQUESTED],total[c][VSM_DUP_USABLE],total[c][VSM_COMPARE],total[c][VSM_COLLISION]);
}
'''
normal=pre+block+probe+suf
old='    return hash;\n}\nstatic bool value_scope_row'
assert normal.count(old)==1
forced='#define FORCE_SCOPE_COLLISIONS 1\n'+normal.replace(old,'    return 1u;\n}\nstatic bool value_scope_row')
compiler=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'clang++')
lli=compiler.with_name('lli')
with tempfile.TemporaryDirectory() as d:
    for name,source in [('normal',normal),('forced',forced)]:
        for opt in ('0','2','s'):
            p=pathlib.Path(d)/(name+'.bc')
            subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(r/'src'),'-emit-llvm','-c','-o',str(p),'-'],input=source,text=True,check=True)
            subprocess.run([str(lli),str(p)],check=True)
