// Positive ordinary alias-reuse fixture for original bone-binding lookup only.
// Actual source FindBone, text comparison, array ownership and Build order;
// typed synthetic rest/tag transforms, no model data, renderer or parser.
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "granny/array.h"
static unsigned checks,cases;
static uint64_t find_calls,compare_calls,inverse_calls,multiply_calls,trace;
static uint64_t total_base_find,total_fast_find,total_base_cmp,total_fast_cmp;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u case%u\n",checks,cases);abort();}}
void MemoryCopy(void*d,const void*s,uint32 n){if(n)memcpy(d,s,n);}
void MemorySet(void*d,uint8 b,uint32 n){if(n)memset(d,b,n);}
void *operator new(size_t n){void*p=malloc(n?n:1);if(!p)abort();return p;}
void *operator new[](size_t n){return operator new(n);}
void operator delete(void*p){free(p);}
void operator delete[](void*p){free(p);}
static char ToLower(char c){return c>='A'&&c<='Z'?char(c+('a'-'A')):c;}
int CompareText(char const*,char const*,bool);
struct string {
 const char *text;
 int Compare(const string &other)const{++compare_calls;return CompareText(text,other.text,true);}
};
struct transform {
 uint32 x;
 transform():x(0x13579bdfu){}
 explicit transform(uint32 b):x(b){}
};
static transform Inverse(const transform &t){
 ++inverse_calls;trace=(trace*0x100000001b3ull)^((uint64_t)t.x<<1|1);return transform(0u-t.x);
}
static transform Multiply(const transform &a,const transform &b){
 ++multiply_calls;trace=(trace*0x100000001b3ull)^((uint64_t)a.x<<33)^((uint64_t)b.x<<1);
 return transform(a.x*33u+b.x);
}
struct bone { string Name;transform Rest;const transform&GetRest()const{return Rest;} };
struct skeleton {
 bone data[64];uint32 count;
 bone*GetFirstBone(){return data;}
 bone*GetEndBone(){return data+count;}
};
bone *FindBone(skeleton&,string const&);
struct bone_binding {
 array<transform> Offsets;array<bone*> Bones;
 int BuildBase(skeleton&,skeleton&,skeleton&,uint32,string const*);
 int BuildFast(skeleton&,skeleton&,skeleton&,uint32,string const*);
};
