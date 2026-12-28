// One piece of work of the engine's thread at a time, done aside while that thread goes on: Granny moves the models and works out their meshes (include/skinning.h).
// It is a loan: from port_aside to port_aside_wait everything of Granny belongs to this thread, afterwards again to the engine. So nothing is copied and nothing locked;
// every function of Granny waits first (granny/call_log.cpp).
#include <SDL3/SDL.h>
#include "port.h"

namespace {
SDL_Semaphore *begin, *end;
void (*work)();

int SDLCALL run(void *)
{
	port_trace_thread("models");
	port_speed_thread("models");
	for (;;) {
		SDL_WaitSemaphore(begin);
		{
			port_trace_t trace("models");
			work();
		}
		SDL_SignalSemaphore(end);
	}
}

void give(void (*what)())
{
	work = what;
	port_aside_busy = true;
	SDL_SignalSemaphore(begin);
}

void wait()
{
	port_trace_t trace("models", PT_WAIT);
	Uint64 start = SDL_GetTicksNS();
	SDL_WaitSemaphore(end);
	port_sums[PORT_FOR_MODELS] += (unsigned int)((SDL_GetTicksNS() - start) / 1000);
	port_aside_busy = false;
}
}

// Once; the thread stays until the program ends. Without it, or DUKEMP_ASIDE=0, the engine does the work itself.
void port_aside_start()
{
	const char *wanted = SDL_getenv("DUKEMP_ASIDE");
	if (port_aside || (wanted ? *wanted == '0' : !port_threads(3)) || !(begin = SDL_CreateSemaphore(0)) || !(end = SDL_CreateSemaphore(0)))
		return;
	SDL_PropertiesID p = SDL_CreateProperties();
	SDL_SetPointerProperty(p, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)run);
	SDL_SetStringProperty(p, SDL_PROP_THREAD_CREATE_NAME_STRING, "models");
	SDL_SetNumberProperty(p, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, 1 << 18);  // the Vita gives only 64 KB
	if (SDL_CreateThreadWithProperties(p)) {
		port_aside = give;
		port_aside_wait = wait;
	}
	SDL_DestroyProperties(p);
}
