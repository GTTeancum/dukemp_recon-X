#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include "port.h"
#if defined(DUKEMP_XBOX)
extern "C" uint32_t __stdcall test_open(const char *,const char *,const char *,const char *,uint32_t *) __asm__("_GrannyOpenVersion@20.granny");
extern "C" uint32_t __stdcall test_close(uint32_t) __asm__("_GrannyClose@4.granny");
#else
extern "C" uint32_t test_open(const char *,const char *,const char *,const char *,uint32_t *) __asm__("GrannyOpenVersion.granny");
extern "C" uint32_t test_close(uint32_t) __asm__("GrannyClose.granny");
#endif
static struct {void *p;size_t bytes;} live[4096];
static unsigned nlive,marker,fail_stage,seen,injected,bad;
static size_t bytes_live;
extern "C" void port_granny_test_mark(unsigned x){if(marker||x<1||x>4)bad++;marker=x;}
extern "C" void *port_granny_test_alloc(size_t n){unsigned stage=marker;marker=0;if(stage){seen|=1u<<stage;if(stage==fail_stage){injected++;return 0;}}void *p=malloc(n);if(!p)return 0;if(nlive==4096){bad++;free(p);return 0;}live[nlive].p=p;live[nlive++].bytes=n;bytes_live+=n;return p;}
extern "C" void port_granny_test_free(void *p){if(!p)return;unsigned i=0;while(i<nlive&&live[i].p!=p)++i;if(i==nlive){bad++;return;}bytes_live-=live[i].bytes;live[i]=live[--nlive];free(p);}
static uint32_t open_actual(uint32_t *h){return test_open("1.2b","win32","10-4-2000","(C) Copyright 1999-2000 RAD Game Tools, Inc.  All Rights Reserved.",h);}
static int warm(void){marker=fail_stage=seen=injected=0;uint32_t h=0xffffffffu;if(open_actual(&h)!=0||h==0xffffffffu||marker||bad||seen!=30u||injected)return 1;return test_close(h)!=0;}
extern "C" int duke_granny_alloc_check(volatile uint32_t *w){if(!port_open_module("granny")||bad||warm())return 1;unsigned baseline=nlive;size_t bytes=bytes_live;if(bytes>0xffffffffu)return 2;w[0]=baseline;w[1]=(uint32_t)bytes;for(unsigned st=1;st<=4;++st){marker=seen=injected=0;fail_stage=st;uint32_t h=0xffffffffu;uint32_t result=open_actual(&h);fail_stage=0;unsigned i=2+7*(st-1);w[i]=result;w[i+1]=h;w[i+2]=seen;w[i+3]=injected;w[i+4]=nlive;w[i+5]=(uint32_t)bytes_live;w[i+6]=bad;if(result==0&&h!=0xffffffffu)test_close(h);if(result!=(st==1?3u:1u)||h!=0xffffffffu||seen!=(st==1?2u:30u)||injected!=1||marker||bad||nlive!=baseline||bytes_live!=bytes)return 2+st;}if(warm()||nlive!=baseline||bytes_live!=bytes)return 7;w[30]=nlive;w[31]=(uint32_t)bytes_live;return 0;}
