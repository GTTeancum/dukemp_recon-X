#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include "xbox_memory.h"
static unsigned long long checks;
static void ck(bool yes){++checks;if(!yes){printf("HOLD %llu\n",checks);abort();}}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
static unsigned queries;
bool port_xbox_memory_info(port_xbox_memory_t*out){++queries;out->total_pages=16384;out->available_pages=1u+(queries*137u)%16000u;out->page_bytes=4096;return true;}
struct vec3_t {float v[3];vec3_t(float a=0,float b=0,float c=0){v[0]=a;v[1]=b;v[2]=c;}};
static bool snd_playing(int sound){return sound==2;}
#define __min(a,b) ((a)<(b)?(a):(b))
