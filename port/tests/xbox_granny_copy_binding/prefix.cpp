// Positive typed mesh-binding clone fixture, no parser or media.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "granny/array.h"
#include "granny/growing_array.h"
#include "granny/weight_word.h"
static unsigned checks,cases;
static uint64_t copied,baseline_bytes,skipped_bytes;
static bool track;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u case%u\n",checks,cases);abort();}}
void MemoryCopy(void *d,const void *s,uint32 n){if(track)copied+=n;if(n)memcpy(d,s,n);}
void MemorySet(void *d,uint8 b,uint32 n){if(n)memset(d,b,n);}
void *operator new(size_t n){void *p=malloc(n?n:1);if(!p)abort();return p;}
void *operator new[](size_t n){return operator new(n);}
void operator delete(void *p){free(p);}
void operator delete[](void *p){free(p);}
struct Owner { unsigned refs; unsigned id; };
struct Ref { Owner *p; Ref(Owner *v=0):p(v){if(p)++p->refs;} Ref(const Ref&r):p(r.p){if(p)++p->refs;}
 ~Ref(){if(p){ck(p->refs>0);--p->refs;}} Ref&operator=(const Ref&r){if(this!=&r){if(r.p)++r.p->refs;if(p){ck(p->refs>0);--p->refs;}p=r.p;}return *this;}
};
struct Named { const char *name; const char*GetText() const{return name;} };
struct mesh_bone { Named Name; array<weight_word> Weights; const Named &GetName() const{return Name;} };
class mesh_binding; class skeleton;
class mesh{
public:
 growing_array<mesh_bone> Bones;
 array<uint32> Points;
 uint32 WeightedCount; array<weight_word> Weights; array<uint32> Copies;
 mesh():WeightedCount(0){}
 uint32 GetBoneCount()const{return Bones.GetCount();}
 mesh_bone*GetBones(){return Bones.Begin();}
 void FindHeaviestBones(const mesh_binding&,array<uint32>&);
};
struct MeshRef{
 mesh *ptr; Ref count;
 MeshRef(mesh *m,Owner *o):ptr(m),count(o){}
};
class mesh_binding{
public:
 skeleton *Skeleton;array<uint32> field_4,BoneIndices,BoneOfPoint;
 mesh_binding():Skeleton(0){}
 void Build(mesh&,skeleton*);
};
struct skeleton_mesh{
 Ref field_0;MeshRef Mesh;growing_array<Ref> Textures;mesh_binding Binding;
 skeleton_mesh(const MeshRef &r):Mesh(r){}
};
class skeleton{
public:
 growing_array<skeleton_mesh> Meshes;
 bool FindBone(const char *name,uint32 &i){if(!strcmp(name,"A")){i=2;return true;}if(!strcmp(name,"B")){i=1;return true;}return false;}
 void Relink(){for(uint32 i=0;i<Meshes.GetCount();++i)Meshes[i].Binding.Build(*Meshes[i].Mesh.ptr,this);}
};
struct ResultRef { skeleton *p; skeleton*GetPointer(){return p;} };
