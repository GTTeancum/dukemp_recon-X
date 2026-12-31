// Pure gate/byte parity fixture. Host mock is not real PBGL/WC timing.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "xbox_gl1_wc_copy.h"
static unsigned calls,cases,fast;static uint64_t compares;
extern "C" void pbgl_aligned_copy(void*d,const void*s,unsigned n){++calls;memcpy(d,s,n);}
static void ck(bool ok){if(!ok)abort();}
alignas(16) static unsigned char src[384],dst[384],saved[384],ref[384];
static void fill(unsigned seed){for(unsigned i=0;i<384;++i)src[i]=(unsigned char)(i*29u+seed);memcpy(saved,src,sizeof(src));}
static void eq(const unsigned char*a,const unsigned char*b){for(unsigned i=0;i<384;++i){ck(a[i]==b[i]);++compares;}}
int main(){
 for(unsigned n=0;n<=256;++n)for(unsigned so=0;so<16;++so)for(unsigned d=0;d<16;++d){
  fill(n+so);memset(dst,0xa7,sizeof(dst));memset(ref,0xa7,sizeof(ref));const unsigned before=calls;
  const bool expected=n>=64u&&!so&&!d;
  const bool used=port_xbox_wc_copy_packed(dst+32+d,src+32+so,n);
  ck(used==expected&&calls-before==(unsigned)used);
  if(used){memcpy(ref+32+d,src+32+so,n);++fast;}
  eq(dst,ref);eq(src,saved);
  if(!used){memcpy(dst+32+d,src+32+so,n);memcpy(ref+32+d,src+32+so,n);}
  eq(dst,ref);++cases;
 }
 const unsigned ns[]={64u,128u};for(unsigned n:ns)for(unsigned a=0;a<=128;a+=16)for(unsigned b=0;b<=128;b+=16){
  fill(n+a+b);memcpy(ref,src,sizeof(src));const unsigned before=calls;
  const bool expected=(a>=b?a-b:b-a)>=n;
  const bool used=port_xbox_wc_copy_packed(src+32+a,src+32+b,n);
  ck(used==expected&&calls-before==(unsigned)used);
  if(used){memmove(ref+32+a,saved+32+b,n);++fast;}
  eq(src,ref);++cases;
 }
 fill(13);const unsigned before=calls;
 ck(!port_xbox_wc_copy_packed(nullptr,src,64)&&!port_xbox_wc_copy_packed(dst,nullptr,64));
#if SIZE_MAX>UINT32_MAX
 ck(!port_xbox_wc_copy_packed(dst,src,(size_t)UINT32_MAX+1u));
#endif
 ck(calls==before&&calls==fast);eq(src,saved);
 printf("PASS %u cases %u fast %llu exact backing bytes\n",cases,fast,(unsigned long long)compares);
}
