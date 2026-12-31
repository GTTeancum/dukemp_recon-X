#include "../include/xbox_source_slab_lookup.h"
#include <cstdio>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
struct entry {uintptr_t first;uint32_t stride;};
static bool linear(const entry*table,unsigned n,uintptr_t a,port_xbox_slab_hit &out,uint32_t &probes){
 if(!a)return false;
 for(unsigned i=0;i<n;++i){++probes;uintptr_t f=table[i].first;uint32_t stride=table[i].stride;
  if(!f)return false;
  if(a<f||a-f>=(uintptr_t)stride*256u)continue;
  uintptr_t off=a-f;if(off%stride)return false;
  port_xbox_slab_hit h={f,stride,i,(uint32_t)(off/stride)};out=h;return true;
 }return false;
}
static bool build(const entry*t,unsigned n,port_xbox_slab_lookup &idx){
 idx.clear();if(n>port_xbox_slab_lookup::limit||(n&&!t))return false;
 for(unsigned i=0;i<n;++i)if(!idx.add(t[i].first,t[i].stride,i))return false;
 return true;
}
static bool equal_hit(const port_xbox_slab_hit&a,const port_xbox_slab_hit&b){
 return a.first==b.first&&a.stride==b.stride&&a.slab==b.slab&&a.slot==b.slot;
}
static unsigned long long checks,linear23,index23,select_checks;
static bool compare(const entry*t,unsigned n,const port_xbox_slab_lookup&idx,bool use,uintptr_t a){
 port_xbox_slab_hit x={0,0,0,0},y={0,0,0,0};uint32_t l=0,b=0;
 bool p=linear(t,n,a,x,l);bool q=use?idx.find<true>(a,y,&b):linear(t,n,a,y,b);
 if(p!=q||(p&&!equal_hit(x,y)))return false;
 if(n==23){linear23+=l;index23+=b;}
 ++checks;return true;
}
static uint32_t rng=93215u;
static uint32_t rnd(){rng=rng*1664525u+1013904223u;return rng;}
static bool selections(const entry*t,unsigned n,const port_xbox_slab_lookup&idx,bool use){
 if(!n)return true;
 for(unsigned run=0;run<32;++run){
  bool xfound=false,yfound=false;port_xbox_slab_hit firstx={0,0,0,0},firsty={0,0,0,0};unsigned xcount=0,ycount=0;
  for(unsigned item=0;item<420;++item){
   unsigned slab=rnd()%n,slot=rnd()%256u;uintptr_t a=t[slab].first+(uintptr_t)slot*t[slab].stride;
   port_xbox_slab_hit x={0,0,0,0},y={0,0,0,0};uint32_t l=0,b=0;
   bool xp=linear(t,n,a,x,l);bool yp=use?idx.find<true>(a,y,&b):linear(t,n,a,y,b);
   if(xp!=yp||!xp||!equal_hit(x,y)||x.slab!=slab||x.slot!=slot)return false;
   // Separate original source metadata/eligibility model; neither lookup picks
   // or alters a candidate. Both full traversals continue after choosing.
   bool owner=(item%31u)!=0;bool anon=(t[slab].stride==88u);
   uint32_t expected=(slab<<8)+slot,actual=expected+((item%29u)==0);
   bool xcold=owner&&actual==((x.slab<<8)+x.slot)&&anon==(x.stride==88u)&&((item+run)%17u)==0;
   bool ycold=owner&&actual==((y.slab<<8)+y.slot)&&anon==(y.stride==88u)&&((item+run)%17u)==0;
   if(xcold!=ycold)return false;
   if(xcold&&!xfound){firstx=x;xfound=true;}
   if(ycold&&!yfound){firsty=y;yfound=true;}
   ++xcount;++ycount;
  }
  if(xcount!=420||ycount!=420||xfound!=yfound||(xfound&&!equal_hit(firstx,firsty)))return false;
  ++select_checks;
 }
 return true;
}
int main(){
 entry table[65];port_xbox_slab_lookup idx;
 for(unsigned n=0;n<=65;++n){
  for(unsigned i=0;i<n;++i){table[i].first=0x100000u+(uintptr_t)i*0x10000u;table[i].stride=(i&1)?88u:152u;}
  for(unsigned k=n;k>1;--k){unsigned i=rnd()%k;entry tmp=table[k-1];table[k-1]=table[i];table[i]=tmp;}
  bool use=build(table,n,idx);if(use!=(n<=64))return 1;
  for(unsigned i=0;i<n;++i){
   uintptr_t a=table[i].first;uint32_t stride=table[i].stride;
   if(!compare(table,n,idx,use,a-1)||!compare(table,n,idx,use,a+(uintptr_t)stride*256u)||
      !compare(table,n,idx,use,a+(uintptr_t)stride*256u+1))return 2;
   for(unsigned slot=0;slot<256;++slot){
    uintptr_t pos=a+(uintptr_t)slot*stride;
    if(!compare(table,n,idx,use,pos)||!compare(table,n,idx,use,pos+1))return 3;
   }
  }
  if(!compare(table,n,idx,use,0)||!compare(table,n,idx,use,0x900u))return 4;
  if(!selections(table,n,idx,use))return 5;
 }
 // Pure integer, no invalid pointer access. Ensure unavailable fast index
 // falls back to the unchanged numeric linear precedence/early-failure rule.
 entry overlap[2]={{0x100000u,152},{0x100000u,88}};
 if(build(overlap,2,idx)||!compare(overlap,2,idx,false,0x100000u))return 6;
 overlap[1].first+=1000u;
 if(build(overlap,2,idx)||!compare(overlap,2,idx,false,0x100000u+152u))return 7;
 entry nulls[2]={{0x100000u,152},{0,88}};
 if(build(nulls,2,idx)||!compare(nulls,2,idx,false,0x100000u)||!compare(nulls,2,idx,false,0x200000u))return 8;
 entry wrap[1]={{UINTPTR_MAX-100u,88}};
 if(build(wrap,1,idx)||!compare(wrap,1,idx,false,UINTPTR_MAX-100u))return 9;
 entry bad[1]={{0x100000u,64}};
 if(build(bad,1,idx))return 10;
 if(index23>=linear23||index23==0||checks!=(unsigned long long)(65u*66u/2u)*515u+2u*66u+5u||select_checks!=2080ULL){
  std::printf("counts %llu %llu %llu %llu\n",checks,select_checks,linear23,index23);return 11;
 }
 std::printf("PASS %llu numeric lookup rows, %llu full selection traversals; N=23 linear %llu/index %llu span probes\n",checks,select_checks,linear23,index23);
 return 0;
}
