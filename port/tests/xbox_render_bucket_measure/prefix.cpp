
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
struct LARGE_INTEGER {long long QuadPart;};
static uint64_t tick, qpc_calls,qpf_calls,thread_calls;
extern "C" unsigned long GetCurrentThreadId(void){++thread_calls;return 28;}
static int QueryPerformanceCounter(LARGE_INTEGER *q){++qpc_calls;q->QuadPart=(long long)tick;return 1;}
static int QueryPerformanceFrequency(LARGE_INTEGER *q){++qpf_calls;q->QuadPart=1000000;return 1;}
