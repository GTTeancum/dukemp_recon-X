
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct LARGE_INTEGER {long long QuadPart;};
static uint64_t fake_tick=1000;
static unsigned thread_calls,qpc_calls,qpf_calls;
extern "C" unsigned long GetCurrentThreadId(void){++thread_calls;return 28;}
static bool QueryPerformanceCounter(LARGE_INTEGER *q){++qpc_calls;q->QuadPart=(long long)++fake_tick;return true;}
static bool QueryPerformanceFrequency(LARGE_INTEGER *q){++qpf_calls;q->QuadPart=1000000;return true;}
