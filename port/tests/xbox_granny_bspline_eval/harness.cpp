// Positive B-spline scalar evaluation parity; synthetic ordinary finite data only.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern "C" void evaluate_base(unsigned,unsigned,float,const float*,const float*,float*);
extern "C" void evaluate_fast(unsigned,unsigned,float,const float*,const float*,float*);
static uint64_t checks,cases,outputs;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %llu %llu\n",(unsigned long long)checks,(unsigned long long)cases);abort();}}
static uint32_t bits(float f){uint32_t u;memcpy(&u,&f,4);return u;}
static float makef(uint32_t u){float f;memcpy(&f,&u,4);return f;}
static float add(float a,float b){volatile float r=a+b;return r;}
static float sub(float a,float b){volatile float r=a-b;return r;}
static float mul(float a,float b){volatile float r=a*b;return r;}
static float divf(float a,float b){volatile float r=a/b;return r;}
static uint32_t rnd(uint32_t &s){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
static void oracle(unsigned degree,unsigned c,float t,const float*k,const float*v,float*out){
 if(!degree){for(unsigned i=0;i<c;++i)out[i]=v[i];return;}
 float w[4]={0,0,0,0};
 if(degree==1){
  w[1]=divf(sub(t,k[-1]),sub(k[0],k[-1]));w[0]=sub(1.0f,w[1]);
 }else if(degree==2){
  float from=sub(t,k[-1]),a=divf(from,sub(k[0],k[-1])),b=divf(sub(t,k[-2]),sub(k[0],k[-2])),cc=divf(from,sub(k[1],k[-1]));
  float sum=sub(add(b,a),mul(b,a));w[2]=mul(cc,a);w[1]=sub(sum,w[2]);w[0]=sub(1.0f,sum);
 }else{
  float fk2=sub(t,k[-1]),fk1=sub(t,k[-2]);
  float a=divf(fk2,sub(k[0],k[-1])),b=divf(fk1,sub(k[0],k[-2])),cc=divf(fk2,sub(k[1],k[-1]));
  float d=divf(sub(t,k[-3]),sub(k[0],k[-3])),e=divf(fk1,sub(k[1],k[-2])),f=divf(fk2,sub(k[2],k[-1]));
  float g=mul(sub(1.0f,b),sub(1.0f,a)),h0=mul(sub(1.0f,a),b),h1=mul(sub(1.0f,cc),a),ii=mul(cc,a);
  w[0]=mul(sub(1.0f,d),g);w[1]=add(mul(sub(1.0f,e),add(h0,h1)),mul(g,d));
  w[2]=add(mul(sub(1.0f,f),ii),mul(add(h0,h1),e));w[3]=mul(ii,f);
 }
 for(unsigned i=0;i<c;++i){
  float r=mul(w[0],v[(int)i-(int)(degree*c)]);
  for(unsigned j=1;j<=degree;++j)r=add(r,mul(w[j],v[(int)i-(int)((degree-j)*c)]));
  out[i]=r;
 }
}
static void one(unsigned seed,unsigned degree,unsigned components,unsigned step){
 uint32_t s=0x6d2b79f5u+seed*379u+components*131u;
 float knots[6],values[36],knots_old[6],values_old[36],a[14],b[14],o[14];
 knots[0]=float(int(rnd(s)%257u)-128)*0.125f;
 for(unsigned i=1;i<6;++i)knots[i]=knots[i-1]+float(1+rnd(s)%31u)*0.125f;
 for(unsigned i=0;i<36;++i){
  uint32_t u=rnd(s);values[i]=float(int(u%65537u)-32768)*0.00390625f;
  if((seed+i*7)%31==0)values[i]=makef((u&1)?0x80000000u:0u);
 }
 memcpy(knots_old,knots,sizeof(knots));memcpy(values_old,values,sizeof(values));
 const float t=add(knots[2],mul(sub(knots[3],knots[2]),float(step)*0.125f));
 for(unsigned i=0;i<14;++i)a[i]=b[i]=o[i]=makef(0x3e800000u+17u*i);
 evaluate_base(components,degree,t,knots+3,values+3*components,a+2);
 evaluate_fast(components,degree,t,knots+3,values+3*components,b+2);
 oracle(degree,components,t,knots+3,values+3*components,o+2);
 ck(memcmp(knots,knots_old,sizeof(knots))==0&&memcmp(values,values_old,sizeof(values))==0);
 for(unsigned i=0;i<14;++i){
  if(i>=2&&i<2+components){ck(bits(a[i])==bits(b[i])&&bits(a[i])==bits(o[i]));++outputs;}
  else ck(bits(a[i])==0x3e800000u+17u*i&&bits(b[i])==bits(a[i])&&bits(o[i])==bits(a[i]));
 }
 ++cases;
}
int main(){
 const unsigned components[3]={3,4,9};
 for(unsigned seed=0;seed<256;++seed)for(unsigned d=0;d<=3;++d)for(unsigned c=0;c<3;++c)for(unsigned step=0;step<=8;++step)one(seed,d,components[c],step);
 ck(cases==27648&&outputs==147456);
 printf("PASS %llu checks %llu cases %llu exact outputs\n",(unsigned long long)checks,(unsigned long long)cases,(unsigned long long)outputs);
 return 0;
}
