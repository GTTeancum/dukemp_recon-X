#include <math.h>
#include <stdint.h>
#define sincos port_sincos
#include "../functions/sincos.cpp"
#undef sincos
#include <stdio.h>
#include <string.h>
static unsigned long checks;
#define CHECK(v) do{++checks;if(!(v)){printf("HOLD %lu\n",checks);return 1;}}while(0)
static uint64_t bits(double v){uint64_t r;__builtin_memcpy(&r,&v,sizeof(r));return r;}
static double frombits(uint64_t r){double v;__builtin_memcpy(&v,&r,sizeof(v));return v;}
static void original(double v,double *s,double *c){
    double sn,cs;
    __asm__ volatile("fsincos":"=t"(cs),"=u"(sn):"0"(v));
    *c=cs;*s=sn;
}
static __attribute__((noinline)) void fallback(double v,double *s,double*c){*s=sin(v);*c=cos(v);}
static unsigned short top(){unsigned short sw;__asm__ volatile("fnstsw %0":"=am"(sw));return sw&0x3800;}
static unsigned short cw(){unsigned short c;__asm__ volatile("fnstcw %0":"=m"(c));return c;}
static int verify(double v,bool paired){
 double s=9.0,c=8.0,rs=7.0,rc=6.0,a=5.0;
 const unsigned short t=top(),control=cw();
 if(paired)original(v,&rs,&rc);else fallback(v,&rs,&rc);
 CHECK(top()==t&&cw()==control);
 port_sincos(v,&s,&c);
 CHECK(top()==t&&cw()==control);
 CHECK(bits(s)==bits(rs)&&bits(c)==bits(rc));
 port_sincos(v,&a,&a);
 CHECK(top()==t&&cw()==control&&bits(a)==bits(paired?rs:rc));
 return 0;
}
int main(){
 for(int k=-6433;k<=6433;++k){if(verify((double)k/1024.0,true))return 1;}
 static const uint64_t mant[]={0,1,0x0008000000000000ULL,0x000fffffffffffffULL};
 for(unsigned s=0;s<2;++s)for(unsigned e=1;e<=1025;++e)for(unsigned m=0;m<4;++m){
    const uint64_t mag=((uint64_t)e<<52)|mant[m];
    if(mag>0x401921fb54442d18ULL)continue;
    if(verify(frombits(mag|((uint64_t)s<<63)),true))return 1;
 }
 static const uint64_t admitted[]={0,0x8000000000000000ULL,0x401921fb54442d18ULL,0xc01921fb54442d18ULL,0x401921fb54442d17ULL,0xc01921fb54442d17ULL};
 for(unsigned j=0;j<sizeof(admitted)/sizeof(admitted[0]);++j)if(verify(frombits(admitted[j]),true))return 1;
 static const uint64_t held[]={1,0x8000000000000001ULL,0x000fffffffffffffULL,0x800fffffffffffffULL,0x401921fb54442d19ULL,0xc01921fb54442d19ULL,0x4020000000000000ULL,0xc020000000000000ULL,0x4050000000000000ULL,0xc050000000000000ULL};
 for(unsigned j=0;j<sizeof(held)/sizeof(held[0]);++j)if(verify(frombits(held[j]),false))return 1;
 printf("PASS %lu\n",checks);return 0;
}
