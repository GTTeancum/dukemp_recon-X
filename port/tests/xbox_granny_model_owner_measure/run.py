"""Original growing_array ownership shapes; bounded positive census fixture."""
import pathlib,json,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
edits=json.loads((r/'port/xbox_granny_model_owner_measure_overlay.json').read_text())['changes'][0]['edits']
a=edits[0][2];block=a[a.index('#include <stdint.h>'):a.rindex('#endif\n')].replace('#include "port.h"\n','')
pre=r'''// Synthetic typed ownership shapes, real original growing_array and actual allocator.
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <malloc.h>
#include <string.h>
#include "granny/growing_array.h"
#include "granny/array.h"
static unsigned checks,live;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u\n",checks);abort();}}
void*operator new(size_t n){void*p=malloc(n?n:1);if(!p)abort();++live;return p;}
void*operator new[](size_t n){void*p=malloc(n?n:1);if(!p)abort();++live;return p;}
void operator delete(void*p){if(p){ck(live>0);--live;}free(p);}
void operator delete[](void*p){if(p){ck(live>0);--live;}free(p);}
void MemoryCopy(void*d,const void*s,uint32 n){if(n)memcpy(d,s,n);}
void MemorySet(void*d,uint8 b,uint32 n){if(n)memset(d,b,n);}
static size_t port_block_size(void*p){ck(p!=0);return malloc_usable_size(p);}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
struct bone { unsigned char value[300]; };
struct mesh_bone { unsigned char value[124]; };
struct texture {};
template<class T> struct collection {};
template<class T> struct fixture_owner {
 T*p;bool IsOwned()const{return p!=0;}bool IsArray()const{return false;}T*GetPointer()const{return p;}
};
template<class T> struct counted {
 collection<T>*Owner;fixture_owner<T> Object;uint16 ReferenceCount,LockCount;
 counted():Owner(0),ReferenceCount(0),LockCount(0){Object.p=0;}
};
template<class T> struct reference {
 counted<T>*Counted;
 reference(counted<T>*c=0):Counted(c){if(c)++c->ReferenceCount;}
 reference(const reference&b):Counted(b.Counted){if(Counted)++Counted->ReferenceCount;}
 reference&operator=(const reference&b){if(this!=&b){if(Counted)--Counted->ReferenceCount;Counted=b.Counted;if(Counted)++Counted->ReferenceCount;}return *this;}
 ~reference(){if(Counted)--Counted->ReferenceCount;}
};
struct mesh {growing_array<mesh_bone> Bones;growing_array<array<uint16> > Triangles;};
struct skeleton_mesh {
 reference<mesh> Mesh;growing_array<reference<texture> > Textures;
 skeleton_mesh(counted<mesh>*c):Mesh(c){}
};
struct skeleton {growing_array<bone> Bones;growing_array<skeleton_mesh> Meshes;};
'''
suf=r'''static uint32_t total[5][MOM_NUM],largest[5][MOM_NUM],last[5][MOM_NUM],models,allocated;
static unsigned next_cap(unsigned old,unsigned needed){if(needed<=old)return old;unsigned q=old?2*old:8;return needed>q?needed:q;}
static unsigned append_cap(unsigned n,unsigned cap=0){for(unsigned i=1;i<=n;++i)cap=next_cap(cap,i);return cap;}
template<class T> static void oracle(uint32_t*out,const growing_array<T>&a,unsigned n,unsigned cap){
 ck(a.GetCount()==n);const T*p=a.Begin();ck((p!=0)==(cap!=0));ck(cap>=n);
 const size_t usable=p?malloc_usable_size(const_cast<T*>(p)):0;
 ck(usable>=cap*sizeof(T));++out[MOM_ARRAYS];
 if(p){++out[MOM_OWNERS];++allocated;if(!n)++out[MOM_EMPTY_OWNERS];}
 out[MOM_ELEMENTS]+=n;out[MOM_MINIMUM]+=n*sizeof(T);out[MOM_USABLE]+=usable;
 out[MOM_UPPER_BOUND]+=usable-n*sizeof(T);
}
static void inspect(){
 volatile granny_model_owner_receipt_t&r=duke_granny_model_owner_receipt;
 ck(r.version==1&&r.size==464&&r.models==models&&r.sequence==2*models&&!r.invalid&&r.owner_thread==(models?28u:0u)&&!model_owner_busy);
 for(unsigned c=0;c<5;++c)for(unsigned j=0;j<MOM_NUM;++j)ck(r.total[c][j]==total[c][j]&&r.largest[c][j]==largest[c][j]&&r.last[c][j]==last[c][j]);
}
static void one(unsigned id){
 const unsigned nm=(id*7)%33,nb=1+(id*13)%47;collection<mesh> owner;counted<mesh> c[32];
 uint32_t v[5][MOM_NUM]={};
 {
  skeleton s;s.Bones.SetCount(1);s.Bones.SetCount(nb);oracle(v[0],s.Bones,nb,next_cap(8,nb));
  const unsigned reserve=id%2?nm+3:0;if(reserve)s.Meshes.Reserve(reserve);
  unsigned mesh_capacity=next_cap(0,reserve),last_growth=0;
  for(unsigned i=0;i<nm;++i){
   c[i].Owner=&owner;c[i].Object.p=new mesh;
   const unsigned next=next_cap(mesh_capacity,i+1);if(next!=mesh_capacity){mesh_capacity=next;last_growth=i;}
   {skeleton_mesh x(c+i);s.Meshes.Append(x);}
   const unsigned b=(id+i*3)%20,t=(id+i*7)%15,tex=(id+i*11)%13;
   mesh&m=*c[i].Object.p;
   for(unsigned j=0;j<b;++j)m.Bones.Append(mesh_bone());
   for(unsigned j=0;j<t;++j)m.Triangles.Append(array<uint16>());
   if(!tex&&i%2)s.Meshes[i].Textures.Reserve(3);
   s.Meshes[i].Textures.SetCount(tex);
   ck(c[i].ReferenceCount==1&&!c[i].LockCount);
   oracle(v[2],m.Bones,b,append_cap(b));oracle(v[3],m.Triangles,t,append_cap(t));

  }
  for(unsigned i=0;i<nm;++i){const unsigned tex=(id+i*11)%13;const unsigned cap=(!tex&&i%2&&i>=last_growth)?8:next_cap(0,tex);oracle(v[4],s.Meshes[i].Textures,tex,cap);}
  oracle(v[1],s.Meshes,nm,mesh_capacity);ck(mesh_capacity==append_cap(nm,next_cap(0,reserve)));
  note_model_owner(s,&owner,28);
  for(unsigned k=0;k<5;++k)for(unsigned j=0;j<MOM_NUM;++j){total[k][j]+=v[k][j];last[k][j]=v[k][j];if(v[k][j]>largest[k][j])largest[k][j]=v[k][j];}
  ++models;inspect();
  ck(s.Bones.GetCount()==nb&&s.Meshes.GetCount()==nm);
  for(unsigned i=0;i<nm;++i){ck(c[i].ReferenceCount==1&&!c[i].LockCount&&c[i].Object.IsOwned());ck(c[i].Object.p->Bones.GetCount()==(id+i*3)%20&&c[i].Object.p->Triangles.GetCount()==(id+i*7)%15&&s.Meshes[i].Textures.GetCount()==(id+i*11)%13);}
 }
 for(unsigned i=0;i<nm;++i){ck(!c[i].ReferenceCount&&!c[i].LockCount);delete c[i].Object.p;c[i].Object.p=0;}
 ck(!live);
}
int main(){
 inspect();
 for(unsigned id=0;id<128;++id)one(id);
 ck(allocated==total[0][MOM_OWNERS]+total[1][MOM_OWNERS]+total[2][MOM_OWNERS]+total[3][MOM_OWNERS]+total[4][MOM_OWNERS]);
 printf("PASS %u checks %u models %u actual array owners\n",checks,models,allocated);
 for(unsigned c=0;c<5;++c)printf("cohort%u arrays%u owners%u empty%u elements%u min%u usable%u upper%u\n",c,total[c][MOM_ARRAYS],total[c][MOM_OWNERS],total[c][MOM_EMPTY_OWNERS],total[c][MOM_ELEMENTS],total[c][MOM_MINIMUM],total[c][MOM_USABLE],total[c][MOM_UPPER_BOUND]);
}
'''
compiler=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'clang++')
lli=compiler.with_name('lli')
with tempfile.TemporaryDirectory() as d:
 for opt in ('0','2','s'):
    p=pathlib.Path(d)/('fixture-'+opt+'.bc')
    subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(r/'src'),'-I'+str(r/'port/include'),'-emit-llvm','-c','-o',str(p),'-'],input=pre+block+suf,text=True,check=True)
    subprocess.run([str(lli),str(p)],check=True)
