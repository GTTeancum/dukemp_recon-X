// The thread beside that of the engine. It does two kinds of work, one after the other, in the order they are given:
// - what the engine has written down is drawn (render_batch.h): the light of lamps, the state and the vertices for OpenGL;
// - Granny moves the models and works out their meshes (include/skinning.h). It is a loan: from port_aside to port_aside_wait everything of Granny belongs to this
//   thread, afterwards again to the engine. So nothing is copied and nothing locked; every function of Granny waits first (granny/call_log.cpp).
// Only the engine gives work and waits for it.
#include <SDL3/SDL.h>
#include "port.h"

namespace {
enum { MOST = 8 };
struct job_t {
	void (*f)(void *);
	void *arg;
	const char *name;
} jobs[MOST];
SDL_Semaphore *begin, *end;
unsigned int given, over;  // jobs until now; over: that the engine knows of
SDL_AtomicInt worked;      // microseconds
unsigned int granny;       // its job
void (*granny_work)();

int SDLCALL run(void *)
{
	port_trace_thread("models");
	port_speed_thread("models");
	for (unsigned int k = 1;; k++) {
		{
			port_trace_t trace("no job", PT_IDLE);
			SDL_WaitSemaphore(begin);
		}
		const job_t &j = jobs[k % MOST];
		Uint64 start = SDL_GetTicksNS();
		unsigned int waited = port_sums[PORT_BLOCKS];
		{
			port_trace_t trace(j.name);
			j.f(j.arg);
		}
		SDL_AddAtomicInt(&worked, (int)((SDL_GetTicksNS() - start) / 1000 - (port_sums[PORT_BLOCKS] - waited)));
		SDL_SignalSemaphore(end);
	}
}

bool is_over(unsigned int job)
{
	while (over != given && SDL_TryWaitSemaphore(end))
		over++;
	return (int)(over - job) >= 0;
}

void wait(unsigned int job)
{
	if (is_over(job))
		return;
	port_trace_t trace("models", PT_WAIT);
	Uint64 start = SDL_GetTicksNS();
	for (; (int)(over - job) < 0; over++)
		SDL_WaitSemaphore(end);
	Uint64 waited = SDL_GetTicksNS() - start;
	port_sums[PORT_FOR_MODELS] += (unsigned int)(waited / 1000);
	port_gl_waited += waited;
}

unsigned int give(void (*f)(void *), void *arg, const char *name)
{
	if (given - over == MOST - 1)
		wait(over + 1);
	job_t &j = jobs[++given % MOST];
	j.f = f;
	j.arg = arg;
	j.name = name;
	port_trace_count("jobs", (int)(given - over));
	SDL_SignalSemaphore(begin);
	return given;
}

void do_granny(void *) { granny_work(); }

void lend_granny(void (*what)())
{
	granny_work = what;
	port_aside_busy = true;
	granny = give(do_granny, 0, "models");
}

void wait_granny()
{
	wait(granny);
	port_aside_busy = false;
}
}

unsigned long long port_work_time() { return (unsigned int)SDL_GetAtomicInt(&worked) * 1000ull; }

// Once; the thread stays until the program ends. Without it, or DUKEMP_ASIDE=0, the engine does the work itself.
void port_aside_start()
{
	const char *wanted = SDL_getenv("DUKEMP_ASIDE");
	if (port_work || (wanted ? *wanted == '0' : !port_threads(2)) || !(begin = SDL_CreateSemaphore(0)) || !(end = SDL_CreateSemaphore(0)))
		return;
	SDL_PropertiesID p = SDL_CreateProperties();
	SDL_SetPointerProperty(p, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)run);
	SDL_SetStringProperty(p, SDL_PROP_THREAD_CREATE_NAME_STRING, "models");
	SDL_SetNumberProperty(p, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, 1 << 20);  // the Vita gives only 64 KB, and shaders put the vertices of a mesh there
	if (SDL_CreateThreadWithProperties(p)) {
		port_work = give;
		port_work_over = is_over;
		port_work_wait = wait;
		port_aside = lend_granny;
		port_aside_wait = wait_granny;
	}
	SDL_DestroyProperties(p);
}
