// Timelines of the threads, for finding out who waits for whom: DUKEMP_TRACE=FILE writes one that ui.perfetto.dev and chrome://tracing open and that
// port/tools/trace.py sums up. Without it each place costs a comparison. The clock is that of the computer, also where DUKEMP_STEP gives the game another one.
// Every span has two lengths: how long it took, and how long the processor worked for the thread in it (tdur). What is missing between them was spent asleep in the
// system or a driver, or ready and without a core; the last is counted for each frame as `ready' where Linux tells it (schedstat).
#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
#if defined(__linux__) || defined(__APPLE__) || defined(__SWITCH__)
#include <time.h>
#endif
#ifdef __linux__
#include <fcntl.h>
#include <unistd.h>
#include <sys/syscall.h>
#endif
#include "port.h"

bool port_trace_on, port_plain, port_compare;

namespace {

enum { TRACKS = 8, DEPTH = 16, NAMES = 64, ROOM = 1 << 19 };
struct span_t {
	Uint64 at;           // nanoseconds
	Uint32 length, work;
	Sint32 value;
	Uint8 name, kind;    // of a number: the place where it was noted is its thread
};
struct track_t {
	SDL_ThreadID id;
	const char *name;
	span_t *spans;
	int count, depth;
	int open[DEPTH];
	Uint64 work[DEPTH];  // the clock of the thread when each of the open ones began
	int schedstat;       // file, -1: there is none
};
track_t tracks[TRACKS];
SDL_AtomicInt track_count;
char names[NAMES][24];
int name_count;
SDL_SpinLock names_lock;
const char *path;

Uint64 work_ns()
{
#if defined(__linux__) || defined(__APPLE__)
	timespec t;
	clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
	return t.tv_sec * 1000000000ull + t.tv_nsec;
#else
	return 0;  // not known; the spans have only a length then
#endif
}

track_t *mine()
{
	SDL_ThreadID id = SDL_GetCurrentThreadID();
	int n = SDL_GetAtomicInt(&track_count);
	for (int k = 0; k < n && k < TRACKS; k++)
		if (tracks[k].id == id)
			return &tracks[k];
	n = SDL_AddAtomicInt(&track_count, 1);
	if (n >= TRACKS)
		return 0;
	track_t *t = &tracks[n];
	t->schedstat = -1;
#ifdef __linux__
	char file[64];
	SDL_snprintf(file, sizeof(file), "/proc/self/task/%ld/schedstat", (long)syscall(SYS_gettid));
	t->schedstat = open(file, O_RDONLY);
#endif
	t->spans = (span_t *)malloc(ROOM * sizeof(span_t));  // the system gives the memory when it is written to
	t->id = id;
	return t;
}

int number(const char *name)  // the name of a process of the engine does not stay
{
	for (int k = 0; k < name_count; k++)
		if (!SDL_strncmp(names[k], name, sizeof(names[0]) - 1))
			return k;
	SDL_LockSpinlock(&names_lock);
	int k = name_count;
	if (k < NAMES) {
		SDL_strlcpy(names[k], name, sizeof(names[0]));
		name_count = k + 1;
	}
	SDL_UnlockSpinlock(&names_lock);
	return SDL_min(k, NAMES - 1);
}

span_t *add(track_t *t, const char *name, int kind, int value)
{
	if (!t || !t->spans || t->count == ROOM)
		return 0;
	span_t *s = &t->spans[t->count++];
	s->name = (Uint8)number(name);
	s->kind = (Uint8)kind;
	s->value = value;
	s->length = s->work = 0;
	s->at = SDL_GetTicksNS();
	return s;
}

}

static struct { const char *what; int count, different; } checks[8];  // only the engine's thread

static void print_check(int i)
{
	fprintf(stderr, "check: %s: %d compared, %d different\n", checks[i].what, checks[i].count, checks[i].different);
}

static void print_checks()
{
	for (int i = 0; i < 8 && checks[i].what; i++)
		print_check(i);
}

void port_compared(const char *what, bool same)
{
	int i = 0;
	while (i < 7 && checks[i].what && strcmp(checks[i].what, what))
		i++;
	checks[i].what = what;
	checks[i].count++;
	if (!same && checks[i].different++ < 10)
		fprintf(stderr, "check: %s: number %d is DIFFERENT\n", what, checks[i].count);
	if (checks[i].count % 1000 == 0)  // a program that is ended from outside prints no sum
		print_check(i);
}

void port_trace_start()
{
	const char *plain = SDL_getenv("DUKEMP_PLAIN");
	port_plain = plain && *plain == '1';
	const char *check = SDL_getenv("DUKEMP_CHECK");
	port_compare = check && *check == '1' && !port_plain;
	if (port_compare)
		atexit(print_checks);
	path = SDL_getenv("DUKEMP_TRACE");
	port_trace_on = path && *path;
}

void port_trace_thread(const char *name)
{
	if (track_t *t = port_trace_on ? mine() : 0)
		t->name = name;
}

void port_trace_begin(const char *name, int kind, int value)
{
	track_t *t = mine();
	if (!t || t->depth == DEPTH)
		return;
	add(t, name, kind, value);
	t->open[t->depth] = t->count - 1;
	t->work[t->depth++] = work_ns();
}

void port_trace_end()
{
	track_t *t = mine();
	if (!t || !t->depth)
		return;
	Uint64 work = work_ns() - t->work[--t->depth];
	if (t->count == ROOM)
		return;
	span_t *s = &t->spans[t->open[t->depth]];
	s->length = (Uint32)(SDL_GetTicksNS() - s->at);
	s->work = (Uint32)SDL_min(work, 0xffffffffu);
}

void port_trace_count(const char *name, int value)
{
	if (port_trace_on)
		add(mine(), name, PT_NUMBER, value);
}

// Between two frames of this thread: how long it was ready in the last one, but had no core
void port_trace_frame()
{
	track_t *t = port_trace_on ? mine() : 0;
	if (!t)
		return;
#ifdef __linux__
	char text[64];
	int n = t->schedstat < 0 ? 0 : (int)pread(t->schedstat, text, sizeof(text) - 1, 0);
	if (n > 0) {
		text[n] = 0;
		unsigned long long ran, ready;
		if (sscanf(text, "%llu %llu", &ran, &ready) == 2)
			add(t, "ready", PT_NUMBER, (int)(ready / 1000));
	}
#endif
}

void port_trace_save()
{
	static const char *const kinds[] = { "work", "wait", "show", "idle" };
	if (!port_trace_on)
		return;
	port_trace_on = false;
	FILE *f = fopen(path, "w");
	if (!f)
		return;
	fputs("{\"displayTimeUnit\":\"ms\",\"traceEvents\":[\n", f);
	int n = SDL_min(SDL_GetAtomicInt(&track_count), (int)TRACKS);
	for (int k = 0; k < n; k++) {
		const track_t *t = &tracks[k];
		fprintf(f, "{\"ph\":\"M\",\"pid\":1,\"tid\":%d,\"name\":\"thread_name\",\"args\":{\"name\":\"%s\"}},\n", k + 1, t->name ? t->name : "?");
		for (int i = 0; i < t->count; i++) {
			const span_t &s = t->spans[i];
			if (s.kind == PT_NUMBER)
				fprintf(f, "{\"ph\":\"C\",\"pid\":1,\"tid\":%d,\"ts\":%.3f,\"name\":\"%s\",\"args\":{\"n\":%d}},\n", k + 1, s.at / 1000.0, names[s.name], (int)s.value);
			else if (s.length)
				fprintf(f, "{\"ph\":\"X\",\"pid\":1,\"tid\":%d,\"ts\":%.3f,\"dur\":%.3f,\"tdur\":%.3f,\"cat\":\"%s\",\"name\":\"%s\",\"args\":{\"n\":%d}},\n", k + 1, s.at / 1000.0,
					s.length / 1000.0, s.work / 1000.0, kinds[s.kind], names[s.name], (int)s.value);
		}
	}
	fputs("{\"ph\":\"M\",\"pid\":1,\"name\":\"process_name\",\"args\":{\"name\":\"dukemp\"}}]}\n", f);
	fclose(f);
}
