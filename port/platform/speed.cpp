// For devices that nobody of us has: every ten seconds the log tells those who try the game how fast it is and what holds it up. Always on the Vita, elsewhere with
// DUKEMP_SPEED=1. It needs no memory and next to no time: the system counts the work of the threads, and the rest are sums. For single frames there is trace.cpp.
#include <SDL3/SDL.h>
#ifdef __vita__
#include <malloc.h>
#include <psp2/kernel/threadmgr.h>
#include <vitaGL.h>
#elif defined(__linux__)
#include <pthread.h>
#include <time.h>
#endif
#include "port.h"

unsigned int port_sums[PORT_SUMS];

namespace {
enum { THREADS = 8, LONGEST = 200 };

struct thread_t {
	const char *name;
	Uint64 before;
#ifdef __vita__
	SceUID id;
	SceUInt32 interrupted, moved;
#elif defined(__linux__)
	clockid_t clock;
#endif
} threads[THREADS];
SDL_AtomicInt thread_count;

int frames[LONGEST + 1];  // so many took 0 to 1 ms, 1 to 2 ms and so on; the last: longer
unsigned int before[PORT_SUMS];
Uint64 begin, last, longest;

// The time that the processor has worked for a thread, in microseconds. On the Vita the unit is what others report of it; compare "by the clock".
Uint64 worked(thread_t *t, char *more, int size)
{
	*more = 0;
#ifdef __vita__
	SceKernelThreadInfo info;
	SDL_zero(info);
	info.size = sizeof(info);
	if (sceKernelGetThreadInfo(t->id, &info) < 0)
		return t->before;
	SDL_snprintf(more, size, " (core %d, moved %u, interrupted %u)", (int)info.lastExecutedCpuId, (unsigned)info.changeCpuCount - (unsigned)t->moved, (unsigned)(info.threadPreemptCount - t->interrupted));
	t->moved = info.changeCpuCount;
	t->interrupted = info.threadPreemptCount;
	return info.runClocks;
#elif defined(__linux__)
	timespec now;
	return clock_gettime(t->clock, &now) ? t->before : now.tv_sec * 1000000ull + now.tv_nsec / 1000;
#else
	return 0;
#endif
}

// So many of a hundred frames took no longer
int part(int of, int count)
{
	int k = 0;
	for (int sum = frames[0]; k < LONGEST && (Sint64)sum * 100 < (Sint64)count * of; sum += frames[++k])
		;
	return k + 1;
}
}

// Of the thread that calls, once; a second one with the name takes the place of the first
void port_speed_thread(const char *name)
{
	int count = SDL_min(SDL_GetAtomicInt(&thread_count), (int)THREADS), k = 0;
	for (; k < count; k++) {
		const char *other = (const char *)SDL_GetAtomicPointer((void **)&threads[k].name);  // 0: one that starts at the same moment
		if (other && !SDL_strcmp(other, name))
			break;
	}
	if (k == count && (k = SDL_AddAtomicInt(&thread_count, 1)) >= THREADS)
		return;
	thread_t *t = &threads[k];
#ifdef __vita__
	t->id = sceKernelGetThreadId();
#elif defined(__linux__)
	pthread_getcpuclockid(pthread_self(), &t->clock);
#endif
	t->before = 0;
	SDL_SetAtomicPointer((void **)&t->name, (void *)name);
}

// After each frame. True every ten seconds: then `text' has three lines for the log, which must have no percent sign: the engine's message() would take it for a format.
bool port_speed(char (*text)[256])
{
#ifndef __vita__
	static const char *asked = SDL_getenv("DUKEMP_SPEED");
	if (!asked || *asked != '1')
		return false;
#endif
	Uint64 now = SDL_GetTicksNS();
	if (last) {
		Uint64 took = now - last;
		longest = SDL_max(longest, took);
		frames[SDL_min(took / 1000000, (Uint64)LONGEST)]++;
	} else
		begin = now;
	last = now;
	if (now - begin < 10000000000ull)
		return false;

	int count = 0, in60 = 0, in30 = 0;
	for (int k = 0; k <= LONGEST; k++) {
		count += frames[k];
		in60 += k < 18 ? frames[k] : 0;
		in30 += k < 35 ? frames[k] : 0;
	}
	SDL_snprintf(text[0], sizeof(text[0]), "%.1f frames in a second; of 100 frames 50 are within %d ms, 95 within %d, 99 within %d, the longest %d; %d are as for 60 a second, %d as for 30",
		count * 1e9 / (now - begin), part(50, count), part(95, count), part(99, count), (int)(longest / 1000000), in60 * 100 / count, in30 * 100 / count);

#if defined(__vita__) || defined(__linux__)
	int at = SDL_snprintf(text[1], sizeof(text[1]), "ms of work in a frame:");
#else
	int at = SDL_snprintf(text[1], sizeof(text[1]), "ms of work in a frame: not known on this system;");
#endif
	for (int k = 0; k < SDL_min(SDL_GetAtomicInt(&thread_count), (int)THREADS) && at < (int)sizeof(text[1]); k++) {
		thread_t *t = &threads[k];
		char more[64];
		if (!t->name)
			continue;
		Uint64 work = worked(t, more, sizeof(more));
		at += SDL_snprintf(text[1] + at, sizeof(text[1]) - at, " %s %.2f%s", t->name, (work - t->before) / 1000.0 / count, more);
		t->before = work;
	}

	double each[PORT_SUMS];
	for (int k = 0; k < PORT_SUMS; k++) {
		unsigned int sum = port_sums[k];
		each[k] = (double)(sum - before[k]) / count;
		before[k] = sum;
	}
	at = SDL_snprintf(text[2], sizeof(text[2]), "in a frame: %.0f draws, %.0f corners, %.1f KB of textures; ms by the clock: opengl %.2f and %.2f to show it, the engine waited %.2f for that and %.2f for models",
		each[PORT_DRAWS], each[PORT_CORNERS], each[PORT_TEXTURES] / 1024, each[PORT_DRAWN] / 1000, each[PORT_SHOWN] / 1000, each[PORT_FOR_GL] / 1000, each[PORT_FOR_MODELS] / 1000);
#ifdef __vita__
	if (at < (int)sizeof(text[2]))
		SDL_snprintf(text[2] + at, sizeof(text[2]) - at, "; MB: %d used, free for textures %d + %d", (int)(mallinfo().uordblks >> 20), (int)(vglMemFree(VGL_MEM_VRAM) >> 20), (int)(vglMemFree(VGL_MEM_RAM) >> 20));
#endif
	SDL_zeroa(frames);
	longest = 0;
	begin = last = SDL_GetTicksNS();
	return true;
}
