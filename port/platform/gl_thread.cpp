// A second thread for OpenGL ES. The driver of a small device takes a third of the time of the engine and more; here it works on another core while the engine
// goes on. render.cpp calls OpenGL through a table of functions, and port_gl_thread puts others into it: they write the call down, and the thread makes it later,
// in the same order. A call that answers something, or reads memory of which nobody knows how long it stays, waits until it is done.
// Off where the driver itself has such a thread (Windows, macOS, Linux on a PC). DUKEMP_THREAD=1 or 0 decides otherwise. See docs/ARCHITECTURE.md, "What it costs".
//
// With three cores there is one more thread between the two, for work on vertices: the shapes of the models and the light on them. port_vertices writes such work
// down in the same block; a block goes to that thread first, then to OpenGL. All of it is done in the order in which the engine gave it, and the engine waits for the
// rest before it goes on with the game (port_vertices_end), so nothing of the game changes meanwhile and the result is always the same.
#include <SDL3/SDL.h>
#include "gl_api.h"
#include "port.h"

void vita_cores(bool opengl);  // vita.cpp

namespace {

// Calls go to the thread in blocks. What a call points to lies in the same block, so it is there when the call is made.
enum { BLOCKS = 6, BLOCK = 256 << 10, ENOUGH = 64 << 10, SPARE = 4 << 10 };
struct block_t {
	char *data;
	unsigned int size, used;
};
struct entry_t {
	void (*play)(char *values);  // 0: only data
	unsigned int size;           // with this; + 1: for the thread of the vertices
};

block_t blocks[BLOCKS];
int writing;
SDL_Thread *thread, *vertices;
SDL_Semaphore *filled, *ready, *empty, *done, *shown, *still;
bool ours;                       // the thread has the context
SDL_Window *window;
SDL_GLContext context;

// One of the two threads: takes the blocks from one semaphore, gives them to the next
void work(SDL_Semaphore *from, SDL_Semaphore *to, unsigned int kind)
{
	for (int k = 0;; k = (k + 1) % BLOCKS) {
		SDL_WaitSemaphore(from);
		block_t *b = &blocks[k];
		unsigned int used = b->used;
		for (unsigned int at = 0; at < used;) {
			entry_t *e = (entry_t *)(b->data + at);
			if (e->play && (e->size & 1) == kind)
				e->play((char *)(e + 1));
			at += e->size & ~1;
		}
		SDL_SignalSemaphore(to);
		if (!used)
			return;
	}
}

int SDLCALL work_opengl(void *)
{
#ifdef __vita__
	vita_cores(true);
#endif
	work(vertices ? ready : filled, empty, 0);
	return 0;
}

int SDLCALL work_vertices(void *)
{
	work(filled, ready, 1);
	return 0;
}

SDL_Thread *start(SDL_ThreadFunction f, const char *name)
{
	SDL_PropertiesID p = SDL_CreateProperties();
	SDL_SetPointerProperty(p, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)f);
	SDL_SetStringProperty(p, SDL_PROP_THREAD_CREATE_NAME_STRING, name);
	SDL_SetNumberProperty(p, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, 1 << 20);  // drivers compile shaders on it; the Vita gives only 64 KB
	SDL_Thread *t = SDL_CreateThreadWithProperties(p);
	SDL_DestroyProperties(p);
	return t;
}

void hand_over()
{
	SDL_SignalSemaphore(filled);
	writing = (writing + 1) % BLOCKS;
	SDL_WaitSemaphore(empty);
	blocks[writing].used = 0;
}

void need(unsigned int size)
{
	block_t *b = &blocks[writing];
	if (b->used && b->used + size > b->size) {
		hand_over();
		b = &blocks[writing];
	}
	if (size > b->size) {
		b->data = (char *)SDL_realloc(b->data, size);
		b->size = size;
	}
}

void *enter(void (*play)(char *), unsigned int size, unsigned int kind = 0)
{
	size = (size + sizeof(entry_t) + 7) & ~7;
	need(size);
	block_t *b = &blocks[writing];
	entry_t *e = (entry_t *)(b->data + b->used);
	e->play = play;
	e->size = size + kind;
	b->used += size;
	return e + 1;
}

void signal_done(char *) { SDL_SignalSemaphore(done); }

void finish()
{
	enter(signal_done, 0);
	hand_over();
	SDL_WaitSemaphore(done);
}

struct job_t {
	void (*f)(int);
	int value;
	SDL_Semaphore *after;
};

void play_job(char *p)
{
	job_t *j = (job_t *)p;
	j->f(j->value);
	if (j->after)
		SDL_SignalSemaphore(j->after);
}

void take_job(int on)
{
	if (context && !SDL_GL_MakeCurrent(window, on ? context : 0))
		SDL_Log("GL thread: %s", SDL_GetError());
}

void job(void (*f)(int), int value, SDL_Semaphore *after)
{
	job_t *j = (job_t *)enter(play_job, sizeof(job_t));
	j->f = f;
	j->value = value;
	j->after = after;
}

void take()
{
	ours = true;
	window = SDL_GL_GetCurrentWindow();
	context = SDL_GL_GetCurrentContext();  // none on the Vita, where any thread may draw
	if (context)
		SDL_GL_MakeCurrent(window, 0);
	job(take_job, 1, 0);
}

void *call(void (*play)(char *), unsigned int size, unsigned int kind = 0)
{
	if (!ours)
		take();
	return enter(play, size, kind);
}

// What the thread of the vertices still has to write. Few: the memory of the lit colors and that of the models
struct range_t {
	const char *from, *to;
};
range_t ranges[32];
int range_count;
bool vertices_open, pass_open, busy;
int pass;

struct copy_t {
	void *to;
	const void *from;
	unsigned int size;
};

void play_copy(char *p)
{
	copy_t *c = (copy_t *)p;
	SDL_memcpy(c->to, c->from, c->size);
}

void play_still(char *) { SDL_SignalSemaphore(still); }

// The arguments of a call
template<class... A> struct values_t {
	values_t() {}
	template<class F, class... B> void give(F &f, B... b) const { f(b...); }
};
template<class H, class... T> struct values_t<H, T...> {
	H head;
	values_t<T...> tail;
	values_t(H h, T... t) : head(h), tail(t...) {}
	template<class F, class... B> void give(F &f, B... b) const { tail.give(f, b..., head); }
};

template<class R> struct answer_t {
	R r;
	template<class F, class... A> void ask(F f, A... a) { r = f(a...); }
	R get() { return r; }
};
template<> struct answer_t<void> {
	template<class F, class... A> void ask(F f, A... a) { f(a...); }
	void get() {}
};

template<int N, class T> struct call_t;
template<int N, class R, class... A> struct call_t<N, R(A...)> {
	static R (PORT_GL_CALL *real)(A...);
	struct direct_t {
		answer_t<R> answer;
		void operator()(A... a) { answer.ask(real, a...); }
	};
	struct waiting_t {
		const values_t<A...> *values;
		direct_t *f;
	};
	static void play_later(char *p)
	{
		direct_t f;
		((values_t<A...> *)p)->give(f);
	}
	static R PORT_GL_CALL later(A... a)  // only for functions without an answer
	{
		values_t<A...> *v = (values_t<A...> *)call(play_later, sizeof(values_t<A...>));
		*v = values_t<A...>(a...);
		return R();
	}
	static void play_wait(char *p)
	{
		waiting_t *w = (waiting_t *)p;
		w->values->give(*w->f);
	}
	static R PORT_GL_CALL wait(A... a)
	{
		values_t<A...> values(a...);
		direct_t f;
		waiting_t *w = (waiting_t *)call(play_wait, sizeof(waiting_t));
		w->values = &values;
		w->f = &f;
		finish();
		return f.answer.get();
	}
};
template<int N, class R, class... A> R (PORT_GL_CALL *call_t<N, R(A...)>::real)(A...);

enum {
#define NUMBER(result, name, args) N_##name,
	PORT_GL_FUNCTIONS(NUMBER) PORT_GL_FUNCTIONS_3(NUMBER)
#undef NUMBER
};

// These point to numbers, which are copied behind the arguments.
struct numbers_t {
	GLint place, count;
	unsigned char turned;
};

void play_matrix(char *p)
{
	numbers_t *n = (numbers_t *)p;
	call_t<N_UniformMatrix4fv, void(GLint, GLint, unsigned char, const float *)>::real(n->place, n->count, n->turned, (float *)(n + 1));
}

void PORT_GL_CALL matrix(GLint place, GLint count, unsigned char turned, const float *m)
{
	numbers_t *n = (numbers_t *)call(play_matrix, sizeof(numbers_t) + count * 64);
	n->place = place;
	n->count = count;
	n->turned = turned;
	SDL_memcpy(n + 1, m, count * 64);
}

void play_vectors(char *p)
{
	numbers_t *n = (numbers_t *)p;
	call_t<N_Uniform4fv, void(GLint, GLint, const float *)>::real(n->place, n->count, (float *)(n + 1));
}

void PORT_GL_CALL vectors(GLint place, GLint count, const float *v)
{
	numbers_t *n = (numbers_t *)call(play_vectors, sizeof(numbers_t) + count * 16);
	n->place = place;
	n->count = count;
	SDL_memcpy(n + 1, v, count * 16);
}

void play_delete(char *p)
{
	numbers_t *n = (numbers_t *)p;
	call_t<N_DeleteTextures, void(GLint, const GLuint *)>::real(n->count, (GLuint *)(n + 1));
}

void PORT_GL_CALL delete_textures(GLint count, const GLuint *id)
{
	numbers_t *n = (numbers_t *)call(play_delete, sizeof(numbers_t) + count * 4);
	n->count = count;
	SDL_memcpy(n + 1, id, count * 4);
}


// A part of a texture, four bytes for a pixel: small ones (the light maps, many times in a frame) are copied, large ones wait
struct part_t {
	GLint x, y, width, height;
};
typedef call_t<N_TexSubImage2D, void(GLuint, GLint, GLint, GLint, GLint, GLint, GLuint, GLuint, const void *)> part_call_t;

void play_part(char *p)
{
	part_t *t = (part_t *)p;
	part_call_t::real(GL_TEXTURE_2D, 0, t->x, t->y, t->width, t->height, GL_RGBA, GL_UNSIGNED_BYTE, t + 1);
}

void PORT_GL_CALL texture_part(GLuint target, GLint level, GLint x, GLint y, GLint width, GLint height, GLuint format, GLuint type, const void *data)
{
	unsigned int size = width * height * 4;
	if (target != GL_TEXTURE_2D || level || format != GL_RGBA || type != GL_UNSIGNED_BYTE || size > BLOCK / 4) {
		part_call_t::wait(target, level, x, y, width, height, format, type, data);
		return;
	}
	part_t *t = (part_t *)call(play_part, sizeof(part_t) + size);
	t->x = x;
	t->y = y;
	t->width = width;
	t->height = height;
	SDL_memcpy(t + 1, data, size);
}

}

bool port_gl_thread(port_gl_t *gl)
{
	const char *wanted = SDL_getenv("DUKEMP_THREAD");
#ifdef __vita__
	bool on = !wanted || *wanted != '0';  // SDL does not know its three cores
#elif defined(__ANDROID__) || (defined(__linux__) && (defined(__arm__) || defined(__aarch64__)))  // the second: a Raspberry Pi, which has only OpenGL ES
	bool on = wanted ? *wanted != '0' : SDL_GetNumLogicalCPUCores() > 1;
#else
	bool on = wanted && *wanted == '1';
#endif
	if (!on)
		return false;
#define WAIT(result, name, args) \
	call_t<N_##name, result args>::real = gl->name; \
	if (gl->name) \
		gl->name = call_t<N_##name, result args>::wait;
	PORT_GL_FUNCTIONS(WAIT) PORT_GL_FUNCTIONS_3(WAIT)
#undef WAIT
#define LATER(name, args) \
	if (gl->name) \
		gl->name = call_t<N_##name, void args>::later;
	LATER(ActiveTexture, (GLuint)) LATER(BindBuffer, (GLuint, GLuint)) LATER(BindFramebuffer, (GLuint, GLuint)) LATER(BindTexture, (GLuint, GLuint))
	LATER(BlendFunc, (GLuint, GLuint)) LATER(Clear, (GLuint)) LATER(ClearColor, (float, float, float, float)) LATER(CullFace, (GLuint))
	LATER(DepthFunc, (GLuint)) LATER(DepthMask, (unsigned char)) LATER(DepthRangef, (float, float)) LATER(Disable, (GLuint))
	LATER(DisableVertexAttribArray, (GLuint)) LATER(DrawArrays, (GLuint, GLint, GLint)) LATER(DrawElements, (GLuint, GLint, GLuint, const void *))
	LATER(DrawRangeElements, (GLuint, GLuint, GLuint, GLint, GLuint, const void *)) LATER(Enable, (GLuint)) LATER(EnableVertexAttribArray, (GLuint))
	LATER(FramebufferTexture2D, (GLuint, GLuint, GLuint, GLuint, GLint)) LATER(GenerateMipmap, (GLuint)) LATER(PolygonOffset, (float, float))
	LATER(TexParameteri, (GLuint, GLuint, GLint)) LATER(Uniform1f, (GLint, float)) LATER(Uniform1i, (GLint, GLint))
	LATER(Uniform4f, (GLint, float, float, float, float)) LATER(UseProgram, (GLuint)) LATER(VertexAttrib4f, (GLuint, float, float, float, float))
	LATER(VertexAttribPointer, (GLuint, GLint, GLuint, unsigned char, GLint, const void *)) LATER(Viewport, (GLint, GLint, GLint, GLint))
	LATER(BlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLuint, GLuint))
#undef LATER
	gl->UniformMatrix4fv = matrix;
	gl->Uniform4fv = vectors;
	gl->DeleteTextures = delete_textures;
	gl->TexSubImage2D = texture_part;

	if (!filled) {
		filled = SDL_CreateSemaphore(0);
		empty = SDL_CreateSemaphore(BLOCKS - 1);
		done = SDL_CreateSemaphore(0);
		shown = SDL_CreateSemaphore(1);
		ready = SDL_CreateSemaphore(0);
		still = SDL_CreateSemaphore(0);
	}
	for (int k = 0; k < BLOCKS; k++) {
		blocks[k].data = (char *)SDL_realloc(blocks[k].data, BLOCK);
		blocks[k].size = BLOCK;
		blocks[k].used = 0;
	}
	writing = 0;
	ours = false;
	const char *no_vertices = SDL_getenv("DUKEMP_VERTICES");
	vertices = 0;
#ifndef __vita__
	if (SDL_GetNumLogicalCPUCores() > 2)
#endif
		if (!no_vertices || *no_vertices != '0')
			vertices = start(work_vertices, "vertices");
	thread = start(work_opengl, "opengl");
	return thread != 0;
}

int port_vertices_pass() { return pass_open ? pass : 0; }

void port_vertices_begin()
{
	pass_open = true;
	pass++;
	vertices_open = vertices && thread;
}

void port_vertices_end()
{
	port_vertices_wait();
	vertices_open = pass_open = false;
}

char *port_vertices(void (*play)(char *values), unsigned int size)
{
	if (!vertices_open)
		return 0;
	busy = true;
	return (char *)call(play, size, 1);
}

void port_vertices_writes(const void *to, unsigned int size)
{
	int k = 0;
	while (k < range_count && ranges[k].from != to)
		k++;
	if (k == SDL_arraysize(ranges)) {  // never seen: all is written then, and copied at once
		port_vertices_wait();
		return;
	}
	if (k == range_count) {
		range_count++;
		ranges[k].from = ranges[k].to = (const char *)to;
	}
	ranges[k].to = SDL_max(ranges[k].to, (const char *)to + size);
}

bool port_vertices_pending(const void *p)
{
	for (int k = 0; k < range_count; k++)
		if ((const char *)p >= ranges[k].from && (const char *)p < ranges[k].to)
			return true;
	return false;
}

void port_vertices_forget(const void *from, unsigned int size)
{
	int n = 0;
	for (int k = 0; k < range_count; k++)
		if (ranges[k].from < (const char *)from || ranges[k].from >= (const char *)from + size)
			ranges[n++] = ranges[k];
	range_count = n;
}

bool port_vertices_busy() { return busy; }

bool port_vertices_wait()
{
	if (!busy)
		return false;
	enter(play_still, 0, 1);
	hand_over();
	SDL_WaitSemaphore(still);
	busy = false;
	range_count = 0;
	return true;
}

// One draw and its data stay in one block.
void port_gl_begin(unsigned int size)
{
	if (blocks[writing].used > ENOUGH)
		hand_over();
	need(size + SPARE);
}

void *port_gl_keep(const void *data, unsigned int size)
{
	void *to = call(0, size);
	if (!port_vertices_pending(data))
		return SDL_memcpy(to, data, size);
	copy_t *c = (copy_t *)enter(play_copy, sizeof(copy_t), 1);
	c->to = to;
	c->from = data;
	c->size = size;
	return to;
}

void port_gl_release()
{
	if (!thread || !ours)
		return;
	job(take_job, 0, 0);
	finish();
	ours = false;
	if (context)
		SDL_GL_MakeCurrent(window, context);
}

void port_gl_stop()
{
	if (!thread)
		return;
	port_gl_release();
	if (blocks[writing].used)
		finish();
	blocks[writing].used = 0;  // the end
	SDL_SignalSemaphore(filled);
	SDL_WaitThread(vertices, 0);
	SDL_WaitThread(thread, 0);
	while (SDL_TryWaitSemaphore(empty)) {}
	for (int k = 1; k < BLOCKS; k++)
		SDL_SignalSemaphore(empty);
	thread = vertices = 0;
}

void port_gl_do(void (*f)(int), int value)
{
	if (!thread) {
		f(value);
		return;
	}
	if (!ours)
		take();
	job(f, value, 0);
	finish();
}

// The engine may be one picture ahead, no more: what the player does would be seen later and later.
void port_gl_show(void (*f)(int), int value)
{
	if (!thread) {
		f(value);
		return;
	}
	if (!ours)
		take();
	job(f, value, shown);
	hand_over();
	SDL_WaitSemaphore(shown);
}
