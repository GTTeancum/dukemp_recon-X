// A second thread for OpenGL ES. The driver of a small device takes a third of the time of the engine and more; here it works on another core while the engine
// goes on. render.cpp calls OpenGL through a table of functions, and port_gl_thread puts others into it: they write the call down, and the thread makes it later,
// in the same order. A call that answers something, or reads memory of which nobody knows how long it stays, waits until it is done.
// Off where the driver itself has such a thread (Windows, Linux, macOS). DUKEMP_THREAD=1 or 0 decides otherwise. See docs/ARCHITECTURE.md, "What it costs".
#include <SDL3/SDL.h>
#include "gl_api.h"
#include "port.h"

void vita_cores(bool opengl);  // vita.cpp

namespace {

// Calls go to the thread in blocks. What a call points to lies in the same block, so it is there when the call is made.
enum { BLOCKS = 6, BLOCK = 256 << 10, ENOUGH = 32 << 10, SPARE = 4 << 10 };
struct block_t {
	char *data;
	unsigned int size, used;
};
struct entry_t {
	void (*play)(char *values);  // 0: only data
	unsigned int size;           // with this
};

block_t blocks[BLOCKS];
int writing;
SDL_Thread *thread;
SDL_Semaphore *filled, *empty, *done, *shown;
bool ours;                       // the thread has the context
SDL_Window *window;
SDL_GLContext context;

int SDLCALL work(void *)
{
#ifdef __vita__
	vita_cores(true);
#endif
	for (int k = 0;; k = (k + 1) % BLOCKS) {
		SDL_WaitSemaphore(filled);
		block_t *b = &blocks[k];
		if (!b->used)
			return 0;
		for (unsigned int at = 0; at < b->used;) {
			entry_t *e = (entry_t *)(b->data + at);
			if (e->play)
				e->play((char *)(e + 1));
			at += e->size;
		}
		SDL_SignalSemaphore(empty);
	}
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

void *enter(void (*play)(char *), unsigned int size)
{
	size = (size + sizeof(entry_t) + 7) & ~7;
	need(size);
	block_t *b = &blocks[writing];
	entry_t *e = (entry_t *)(b->data + b->used);
	e->play = play;
	e->size = size;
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

void *call(void (*play)(char *), unsigned int size)
{
	if (!ours)
		take();
	return enter(play, size);
}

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

}

bool port_gl_thread(port_gl_t *gl)
{
	const char *wanted = SDL_getenv("DUKEMP_THREAD");
#ifdef __vita__
	bool on = !wanted || *wanted != '0';  // SDL does not know its three cores
#elif defined(__ANDROID__)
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

	if (!filled) {
		filled = SDL_CreateSemaphore(0);
		empty = SDL_CreateSemaphore(BLOCKS - 1);
		done = SDL_CreateSemaphore(0);
		shown = SDL_CreateSemaphore(1);
	}
	for (int k = 0; k < BLOCKS; k++) {
		blocks[k].data = (char *)SDL_realloc(blocks[k].data, BLOCK);
		blocks[k].size = BLOCK;
		blocks[k].used = 0;
	}
	writing = 0;
	ours = false;
	SDL_PropertiesID p = SDL_CreateProperties();
	SDL_SetPointerProperty(p, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)work);
	SDL_SetStringProperty(p, SDL_PROP_THREAD_CREATE_NAME_STRING, "opengl");
	SDL_SetNumberProperty(p, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, 1 << 20);  // drivers compile shaders on it; the Vita gives only 64 KB
	thread = SDL_CreateThreadWithProperties(p);
	SDL_DestroyProperties(p);
	return thread != 0;
}

// One draw and its data stay in one block.
void port_gl_begin(unsigned int size)
{
	if (blocks[writing].used > ENOUGH)
		hand_over();
	need(size + SPARE);
}

void *port_gl_keep(const void *data, unsigned int size) { return SDL_memcpy(call(0, size), data, size); }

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
	SDL_WaitThread(thread, 0);
	thread = 0;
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
