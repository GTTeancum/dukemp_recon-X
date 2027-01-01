"""Exact within-scope knot equality, positive and fail-closed fixture."""
import pathlib,json,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
edits=json.loads((r/'port/xbox_granny_knot_scope_measure_overlay.json').read_text())['changes'][0]['edits']
a=edits[0][2];block=a[a.index('#include <stdint.h>'):a.rindex('#endif\n')].replace('#include "port.h"\n','')
a=edits[2][2];probe=a[a.index('#include <stdint.h>'):a.rindex('#endif\n')]
pre=r'''// Positive exact duplicate rows within one synthetic unpublished controller scope.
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
suf=r'''static uint32_t totals[KSM_NUM],largest[KSM_NUM],last[KSM_NUM],scopes,values;
struct pair_t {uint32_t count,tag;};
static pair_t oracle[KSM_CAPACITY];
static uint32_t oracle_count;
static uint32_t bits(float f){uint32_t u;memcpy(&u,&f,4);return u;}
static float frombits(uint32_t u){float f;memcpy(&f,&u,4);return f;}
static float value(unsigned tag,unsigned j){
 if(tag==0&&!j)return 0.0f;
 if(tag==1&&!j)return frombits(0x80000000u);
 return float(tag)*0.25f+float(j)*0.5f;
}
struct motion_fixture {
 array<float> k[3];unsigned n[3],tag[3];
 void init(unsigned seed,unsigned index,bool near){
  for(unsigned row=0;row<3;++row){
   n[row]=near?1u+(index+row)%17u:(seed+index*7+row*11)%18;
   tag[row]=near?2u+index*3u+row:(seed+index*3+row*5)%23;
   if(n[row]){
    k[row].Allocate(n[row]+3);
    for(unsigned j=0;j<n[row];++j)k[row][j+3]=value(tag[row],j);
    for(int j=2;j>=0;--j)k[row][j]=k[row][j+1]-1.0f;
   }
  }
 }
 void verify(){
  for(unsigned row=0;row<3;++row){
   ck(k[row].GetCount()==(n[row]?n[row]+3:0));
   if(n[row]){
    float head=value(tag[row],0);
    for(int j=2;j>=0;--j){head-=1.0f;ck(bits(k[row][j])==bits(head));++values;}
    for(unsigned j=0;j<n[row];++j){ck(bits(k[row][j+3])==bits(value(tag[row],j)));++values;}
   }
  }
 }
 ~motion_fixture(){knot_scope_before_destruct();}
};
static void model_note(const motion_fixture &m,uint32_t*v,bool forced){
 ++v[KSM_MOTIONS];
 for(unsigned row=0;row<3;++row)if(m.n[row]){
  const unsigned n=m.n[row]+3,tag=m.tag[row],bytes=n*4;
  const unsigned usable=(unsigned)malloc_usable_size(const_cast<float*>(m.k[row].Begin()));
  ++v[KSM_ROWS];v[KSM_REQUESTED]+=bytes;v[KSM_USABLE]+=usable;
  bool dup=false;
  for(unsigned j=0;j<oracle_count;++j)if(oracle[j].count==n){
   if(forced||oracle[j].tag==tag)++v[KSM_COMPARE];
   if(oracle[j].tag==tag){dup=true;break;}
   if(forced)++v[KSM_COLLISION];
  }
  if(dup){++v[KSM_DUPLICATE];v[KSM_DUP_REQUESTED]+=bytes;v[KSM_DUP_USABLE]+=usable;}
  else{ck(oracle_count<KSM_CAPACITY);oracle[oracle_count].count=n;oracle[oracle_count].tag=tag;++oracle_count;++v[KSM_UNIQUE];}
 }
}
static void inspect(){
 volatile granny_knot_scope_receipt_t&r=duke_granny_knot_scope_receipt;
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x534b5347u&&r.magic[2]==0x314c4758u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==192&&r.sequence==4*scopes&&r.events==2*scopes&&!r.invalid&&!knot_scope_busy);
 ck(r.status==(scopes?1u:0u)&&r.owner_thread==(scopes?28u:0u)&&r.kind==(scopes?2u:0u)&&r.capacity==(scopes?KSM_CAPACITY:0u));
 ck(r.started==scopes&&r.successful==scopes&&!r.failed&&!r.active&&!r.outside_ctor);
 ck(!knot_scope_active&&!knot_scope_token&&!knot_scope_used);
 for(unsigned j=0;j<KSM_CAPACITY;++j)ck(!knot_scope_rows[j].p&&!knot_scope_rows[j].count&&!knot_scope_rows[j].hash);
 for(unsigned j=0;j<KSM_NUM;++j){ck(r.total[j]==totals[j]);ck(r.largest[j]==largest[j]);ck(r.last[j]==last[j]);ck(!knot_scope_current[j]);}
 ck(r.total[KSM_ROWS]==r.total[KSM_UNIQUE]+r.total[KSM_DUPLICATE]);
}
static void one(unsigned seed,unsigned count,bool near,bool forced){
 motion_fixture m[341];uint32_t v[KSM_NUM]={};oracle_count=0;bool result=false;
 {
  knot_scope_probe_t scope(result);ck(scope.token!=0);
  for(unsigned i=0;i<count;++i){
   m[i].init(seed,i,near);model_note(m[i],v,forced);note_knot_scope(m[i].k,28);m[i].verify();
  }
  result=true;
 }
 for(unsigned j=0;j<KSM_NUM;++j){totals[j]+=v[j];last[j]=v[j];if(v[j]>largest[j])largest[j]=v[j];}
 ++scopes;inspect();
 for(unsigned i=0;i<count;++i)m[i].verify();
}
int main(){
 inspect();
 const bool forced=FORCED_HASH!=0;
 for(unsigned seed=0;seed<64;++seed){one(seed,1+seed%37,false,forced);ck(!actual_rows);}
 one(0,341,true,forced);ck(!actual_rows);
 ck(scopes==65&&totals[KSM_DUPLICATE]>0&&largest[KSM_UNIQUE]==1023);
 ck(forced?totals[KSM_COLLISION]>0:totals[KSM_COLLISION]==0);
 printf("PASS %u checks %u scopes %u exact values motifs%u rows%u unique%u dup%u requested%u usable%u dup_req%u dup_usable%u compares%u collisions%u forced%u\n",checks,scopes,values,totals[KSM_MOTIONS],totals[KSM_ROWS],totals[KSM_UNIQUE],totals[KSM_DUPLICATE],totals[KSM_REQUESTED],totals[KSM_USABLE],totals[KSM_DUP_REQUESTED],totals[KSM_DUP_USABLE],totals[KSM_COMPARE],totals[KSM_COLLISION],forced);
}
'''
guard_fixture=r'''static void cleared(uint32_t bit){
 ck((duke_granny_knot_scope_receipt.invalid&bit)!=0);
 ck(!duke_granny_knot_scope_receipt.successful&&!duke_granny_knot_scope_receipt.failed);
 ck(!knot_scope_active&&!knot_scope_used&&!knot_scope_token&&!knot_scope_busy);
 for(unsigned j=0;j<KSM_CAPACITY;++j)ck(!knot_scope_rows[j].p&&!knot_scope_rows[j].count&&!knot_scope_rows[j].hash);
 for(unsigned j=0;j<KSM_NUM;++j)ck(!knot_scope_current[j]&&!duke_granny_knot_scope_receipt.total[j]);
}
int main(){
 const uint32_t token=duke_granny_knot_scope_begin(28);ck(token==1u);
#if GUARD_CASE==1
 // Nested EMPTY scope: reject without any borrowed row or owner access.
 ck(duke_granny_knot_scope_begin(28)==0u);cleared(4u);
#elif GUARD_CASE==2
 // A valid, still-owned ordinary row; invalidate before its destructor.
 {
  array<float> rows[3];rows[0].Allocate(4);
  for(unsigned j=0;j<4;++j)rows[0][j]=(float)j-3.0f;
  note_knot_scope(rows,28);ck(knot_scope_used==1&&knot_scope_active);
  knot_scope_before_destruct();cleared(32u);
  ck(rows[0].GetCount()==4&&rows[0][3]==0.0f);
 }
 ck(!actual_rows);
#elif GUARD_CASE==3
 // Diagnostic capacity only: all 1026 tiny rows are actual ordinary owners.
 // The first unique row beyond the bounded table invalidates BEFORE storage.
 {
  array<float> rows[342][3];
  for(unsigned i=0;i<342;++i)for(unsigned j=0;j<3;++j){
   rows[i][j].Allocate(4);for(unsigned k=0;k<4;++k)rows[i][j][k]=float(i*3+j+2)-3.0f+float(k);
  }
  for(unsigned i=0;i<341;++i){note_knot_scope(rows[i],28);ck(knot_scope_used==3*(i+1));}
  note_knot_scope(rows[341],28);cleared(16u);
 }
 ck(!actual_rows);
#endif
 duke_granny_knot_scope_end(token,1,28);
#if GUARD_CASE==1
 cleared(4u);
#elif GUARD_CASE==2
 cleared(32u);
#else
 cleared(16u);
#endif
 printf("PASS %u guard case%u benign owned rows all cleared\n",checks,(unsigned)GUARD_CASE);
}
'''
normal=pre+'#define FORCED_HASH 0\n'+block+probe+suf
old='    const unsigned char *q=(const unsigned char*)p;\n    uint32_t hash=2166136261u;\n    for(uint32_t i=0;i<bytes;++i)hash=(hash^q[i])*16777619u;\n    return hash;\n'
assert block.count(old)==1
forced=pre+'#define FORCED_HASH 1\n'+block.replace(old,'    (void)p;(void)bytes;return 0;\n')+probe+suf
compiler=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'clang++')
lli=compiler.with_name('lli')
with tempfile.TemporaryDirectory() as d:
    for name,source,flag in [('normal',normal,[]),('forced',forced,[])]+[('guard'+str(k),pre+block+guard_fixture,['-DGUARD_CASE='+str(k)]) for k in (1,2,3)]:
        for opt in ('0','2','s'):
            p=pathlib.Path(d)/(name+'.bc')
            subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(r/'src'),'-emit-llvm','-c','-o',str(p),*flag,'-'],input=source,text=True,check=True)
            subprocess.run([str(lli),str(p)],check=True)
