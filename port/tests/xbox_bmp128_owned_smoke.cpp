// Detached fixed RGB payload equivalence, no files or game state.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "xbox_bmp128_owned.h"
enum{W=128,H=64,N=W*H*3,G=16};
alignas(16) static unsigned char rgb[N+2*G],original[N+2*G],expected[N],seen[N+2*G];
static unsigned cases,calls,guards,rejects;static uint64_t bytes;
struct Sink{long result;unsigned local_calls;const void*owner;};
static void ck(bool yes){if(!yes)abort();}
static long sink(void *context,const void*payload,unsigned n){
 Sink&x=*(Sink*)context;ck(payload==x.owner&&n==N&&x.local_calls==0);
 ++calls;++x.local_calls;
 unsigned accepted=x.result>0?(unsigned)x.result:0u;ck(accepted<=n);
 memcpy(seen+G,payload,accepted);
 ck(!memcmp(payload,expected,N));bytes+=N;
 return x.result;
}
static void one(unsigned seed,long result){
 memset(rgb,0x4d,sizeof(rgb));memset(seen,0xa2,sizeof(seen));
 for(unsigned y=0;y<H;++y)for(unsigned x=0;x<W;++x)for(unsigned k=0;k<3;++k)
    rgb[G+3*(y*W+x)+k]=(unsigned char)(seed*13u+y*23u+x*7u+k*41u+(y^x));
 memcpy(original,rgb,sizeof(rgb));
 // Independent output oracle maps each destination offset to original top RGB.
 for(unsigned y=0;y<H;++y)for(unsigned x=0;x<W;++x)for(unsigned k=0;k<3;++k)
    expected[3*(y*W+x)+k]=original[G+3*((H-1-y)*W+x)+2-k];
 Sink s={result,0,rgb+G};ck(port_xbox_bmp128_write_owned(&s,rgb+G,N,sink)&&s.local_calls==1);
 unsigned accepted=result>0?(unsigned)result:0;ck(!memcmp(seen+G,expected,accepted));bytes+=accepted;
 for(unsigned i=accepted;i<N;++i){ck(seen[G+i]==0xa2);++guards;}
 for(unsigned i=0;i<G;++i){ck(seen[i]==0xa2&&seen[G+N+i]==0xa2);guards+=2;}
 ck(!memcmp(rgb,original,sizeof(rgb)));bytes+=sizeof(rgb);++cases;
}
int main(){
 const long returns[]={N,N-1,4093,1,0,-1};
 for(unsigned seed=0;seed<8;++seed)for(long result:returns)one(seed,result);
 Sink s={N,0,rgb+G};unsigned before=calls;memcpy(original,rgb,sizeof(rgb));
 ck(!port_xbox_bmp128_write_owned(nullptr,rgb+G,N,sink));++rejects;
 ck(!port_xbox_bmp128_write_owned(&s,nullptr,N,sink));++rejects;
 ck(!port_xbox_bmp128_write_owned(&s,rgb+G,N,nullptr));++rejects;
 const size_t bad[]={0,N-1,N+1};for(size_t n:bad){
  ck(!port_xbox_bmp128_write_owned(&s,rgb+G,n,sink));++rejects;
 }
 ck(calls==before&&s.local_calls==0&&!memcmp(rgb,original,sizeof(rgb)));
 printf("PASS %u exact payload cases %u one-write calls %u rejects %llu exact bytes %u guards\n",
    cases,calls,rejects,(unsigned long long)bytes,guards);
}
