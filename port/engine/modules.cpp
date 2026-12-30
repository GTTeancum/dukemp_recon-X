// The modules of the game in one program. Each DLL of the original is a group of objects whose names tools/modules.py made private, so
// that modules see each other only as in the original: p3shared by its names, the others through GetProcAddress. The tables are generated.
#include <string.h>
#include "port.h"
#include "modules.h"

HINSTANCE__ *port_open_module(const char *name)
{
	for (port_module_t *m = port_modules; m->name; m++) {
		if (strcmp(m->name, name))
			continue;
		if (!m->open) {
			m->open = true;
			if (m->needs)
				port_open_module(m->needs);
			for (port_constructor_t const *c = m->first; c < m->last; c++)
				if (*c && *c != (port_constructor_t)-1)
					(*c)();
		}
		return (HINSTANCE__ *)m;
	}
	return 0;
}

void *GetProcAddress(HINSTANCE__ *module, const char *name)
{
	if (!module)
		return 0;
	for (const port_symbol_t *s = ((port_module_t *)module)->symbols; s->name; s++)
		if (!strcmp(s->name, name))
			return s->address;
	return 0;
}

const float (*port_frustum)[4];  // set by the engine, read by the game
port_batches_t port_batches;
port_drawing_t port_drawing;
unsigned int port_batch_number, port_batch_drawn;
bool port_points_stay;
unsigned int (*port_work)(void (*f)(void *), void *arg, const char *name);  // aside.cpp; the checks of single modules have no threads
bool (*port_work_over)(unsigned int job);
void (*port_work_wait)(unsigned int job);
void (*port_aside)(void (*work)());
void (*port_aside_wait)();
bool port_aside_busy;

class port_input_t *port_input;  // controls.cpp

unsigned int port_random = 1;

// The compiler puts it into the place of functions without a body.
extern "C" void __cxa_pure_virtual() { __builtin_trap(); }
