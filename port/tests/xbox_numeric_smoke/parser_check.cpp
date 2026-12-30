#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include "xbox_numeric.h"
static uint32_t float_bits(float f){uint32_t u; memcpy(&u,&f,4); return u;}
static uint64_t double_bits(double f){uint64_t u; memcpy(&u,&f,8); return u;}
extern "C" int duke_numeric_check(volatile uint32_t *r)
{
    char *end;
    const char a[]=" +1.25tail"; double d=port_xbox_strtod(a,&end);
    if(double_bits(d)!=0x3ff4000000000000ULL||strcmp(end,"tail"))return 1; r[0]=1;
    const char b[]="-0"; if(float_bits(port_xbox_strtof(b,&end))!=0x80000000u||*end)return 2; r[0]=2;
    errno=0; const char c[]="1.401298464324817e-45"; if(float_bits(port_xbox_strtof(c,&end))!=1||*end||errno!=ERANGE)return 3; r[0]=3;
    errno=0; const char e[]="0x1p0"; if(port_xbox_strtod(e,&end)!=0||end!=e||errno!=EINVAL)return 4; r[0]=4;
    float v[4]={};
    char left=0,right=0; if(port_xbox_sscanf("< 1.25 -25 .375 >","%c %f %f %f %c",&left,&v[0],&v[1],&v[2],&right)!=5||left!='<'||right!='>'||v[0]!=1.25f||v[1]!=-25.f||v[2]!=.375f)return 5; r[0]=5; r[1]=float_bits(v[0]);r[2]=float_bits(v[1]);r[3]=float_bits(v[2]);
    int index=-1; char name[32]={}; if(port_xbox_sscanf("1.5 -2.5 7 test label","%f %f %d %31[^\n]",&v[0],&v[1],&index,name)!=4||v[0]!=1.5f||v[1]!=-2.5f||index!=7||strcmp(name,"test label"))return 6; r[0]=6;
    v[0]=123.f; errno=0; if(port_xbox_sscanf("12 30","%f %x",&v[0],&index)!=EOF||v[0]!=123.f||errno!=EINVAL)return 7;r[0]=7;
    return 0;
}
