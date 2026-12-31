#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <vector>
using std::vector;
using byte=unsigned char;
void port_qsort_reference(void *,size_t,size_t,int(*)(const void*,const void*));
void port_qsort(void *,size_t,size_t,int(*)(const void*,const void*));
struct State {
 const byte *base; size_t count,size,cursor,calls; unsigned mode; bool replay,bad; vector<byte> trace;
};
static State st;
static bool put(const void *p,size_t n){
 const byte *b=(const byte*)p;
 if(st.replay){
   if(st.cursor>st.trace.size()||n>st.trace.size()-st.cursor||memcmp(st.trace.data()+st.cursor,b,n))return false;
   st.cursor+=n;
 }else{
   const size_t cap=32u*1024u*1024u;
   if(st.trace.size()>cap||n>cap-st.trace.size())return false;
   st.trace.insert(st.trace.end(),b,b+n);
 }
 return true;
}
static int compare(const void *a,const void *b){
 const uintptr_t base=(uintptr_t)st.base,x=(uintptr_t)a,y=(uintptr_t)b;
 const size_t total=st.count*st.size;
 if(!st.size||x<base||y<base||total<st.size||x-base>total-st.size||y-base>total-st.size||
     (x-base)%st.size||(y-base)%st.size||st.calls>=300000){st.bad=true;return 0;}
 const uint32_t offsets[2]={(uint32_t)(x-base),(uint32_t)(y-base)};
 if(!put(offsets,sizeof(offsets))||!put(a,st.size)||!put(b,st.size))st.bad=true;
 ++st.calls;
 const byte *aa=(const byte*)a,*bb=(const byte*)b;
 int ka=aa[0],kb=bb[0];
 if(st.size>1){ka|=(int)aa[1]<<8;kb|=(int)bb[1]<<8;}
 return st.mode?(ka-kb)/16:ka-kb;
}
static uint32_t rng=1;
static uint32_t draw(){rng=rng*1664525u+1013904223u;return rng;}
static unsigned long cases,compares,fixed;
static bool run(size_t size,size_t count,unsigned shift,unsigned pattern,unsigned mode){
 const size_t guard=16,total=size*count,begin=guard+shift,span=begin+total+guard;
 vector<byte> seed(span,0xa5),a,b;
 for(size_t j=0;j<count;++j){
  byte *d=seed.data()+begin+j*size;
  for(size_t k=0;k<size;++k)d[k]=(byte)(draw()>>24);
  unsigned key=pattern==0?(unsigned)j:
               pattern==1?(unsigned)(count-j):
               pattern==2?21u:
               pattern==3?(unsigned)(j%11)*3u:
                          (draw()>>23)&511u;
  d[0]=(byte)key;if(size>1)d[1]=(byte)(key>>8);
  if(size>3){d[2]=(byte)j;d[3]=(byte)(j>>8);}
 }
 a=seed;b=seed;
 st.base=a.data()+begin;st.count=count;st.size=size;st.cursor=st.calls=0;st.mode=mode;st.replay=st.bad=false;st.trace.clear();
 port_qsort_reference(a.data()+begin,count,size,compare);
 if(st.bad)return false;
 const size_t ref_calls=st.calls;
 st.base=b.data()+begin;st.cursor=st.calls=0;st.replay=true;st.bad=false;
 port_qsort(b.data()+begin,count,size,compare);
 if(st.bad||st.cursor!=st.trace.size()||st.calls!=ref_calls||a!=b)return false;
 if(memcmp(a.data(),seed.data(),begin)||memcmp(a.data()+begin+total,seed.data()+begin+total,guard))return false;
 ++cases;fixed+=size==4;compares+=(unsigned long)ref_calls;
 return true;
}
int main(){
 const size_t sizes[]={1,2,3,4,5,8,12,16,100};
 const size_t counts[]={0,1,2,3,4,7,8,9,10,16,31,64,127,256,398,512};
 for(size_t s:sizes)for(size_t n:counts)for(unsigned a=0;a<4;++a)for(unsigned p=0;p<5;++p)for(unsigned m=0;m<2;++m){
   if(!run(s,n,a,p,m)){printf("HOLD size%zu count%zu shift%u pattern%u mode%u case%lu\n",s,n,a,p,m,cases);return 1;}
 }
 printf("PASS %lu cases %lu fixed %lu exact comparator calls\n",cases,fixed,compares);return cases!=5760||fixed!=640;
}
