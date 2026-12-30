#include <stdint.h>
#include <stdio.h>
extern "C" int duke_granny_alloc_check(volatile uint32_t *);
int main(){volatile uint32_t r[32]={};int result=duke_granny_alloc_check(r);printf("result=%d",result);for(unsigned i=0;i<32;++i)printf(" %u",r[i]);puts("");return result;}
