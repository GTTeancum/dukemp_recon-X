// A second thread for OpenGL ES. The driver of a small device takes a third of the time of the engine and more; here it works on another core while the engine
// goes on. render.cpp calls OpenGL through a table of functions, and port_gl_thread puts others into it: they write the call down, and the thread makes it later,
// in the same order. A call that answers something, or reads memory of which nobody knows how long it stays, waits until it is done.
// Off where the driver itself has such a thread (Windows, macOS, Linux on a PC). DUKEMP_THREAD=1 or 0 decides otherwise. See docs/ARCHITECTURE.md, "What it costs".
#include <SDL3/SDL.h>
#include "gl_api.h"
#include "port.h"

void vita_cores(bool opengl);  // vita.cpp

namespace {

// Calls go to the thread in blocks. What a call points to lies in the same block, so it is there when the call is made; what does not fit is waited for instead.
enum { BLOCKS = 6, BLOCK = 256 << 10, ENOUGH = 64 << 10 };
struct block_t {
	char *data;
	unsigned int used;
};
struct entry_t {
	void (*play)(char *values);
	unsigned int size;  // with this
};

port_gl_t real;                  // the functions of the driver
block_t blocks[BLOCKS];
int writing;
SDL_Thread *thread;
SDL_Semaphore *filled, *empty, *done, *shown;
bool ours;                       // the thread has the context
bool taken;                      // and could take it
SDL_Window *window;
SDL_GLContext context;

// Most draws have a few triangles, and each costs the driver as much as a large one. Those that follow each other with no other call between them have the same
// state, so they are made as one.
struct joined_t {
	enum { SMALL = 512, MOST = 4096 };
	int draws, v_count, i_count;
	port_draw_t first;
	char array[PORT_ARRAYS][MOST * 12];
	unsigned short index[MOST * 3];
	void add(const port_draw_t &d);
	bool take(const port_draw_t &d);
	void flush();
} joined;

void joined_t::add(const port_draw_t &d)
{
	int count = d.i_count ? d.i_count : d.v_count;
	for (int k = 0; k < PORT_ARRAYS; k++)
		if (d.has >> k & 1)
			SDL_memcpy(array[k] + v_count * port_array_size[k], d.array[k], d.v_count * port_array_size[k]);
	for (int k = 0; k < count; k++)
		index[i_count + k] = v_count + (d.i_count ? d.index[k] : k);
	v_count += d.v_count;
	i_count += count;
}

// false: it has to be made alone, after the others
bool joined_t::take(const port_draw_t &d)
{
	int count = d.i_count ? d.i_count : d.v_count;
	if (d.mode != GL_TRIANGLES || d.v_count > SMALL || count > SMALL * 3)
		return false;
	if (!draws) {  // copied only if another one follows
		first = d;
		draws = 1;
		v_count = i_count = 0;
		return true;
	}
	int v = draws == 1 ? first.v_count : v_count, i = draws > 1 ? i_count : first.i_count ? first.i_count : first.v_count;
	if (d.has != first.has || v + d.v_count > MOST || i + count > MOST * 3)
		return false;
	if (draws++ == 1)
		add(first);
	add(d);
	return true;
}

void joined_t::flush()
{
	if (draws > 1) {
		port_draw_t d = { GL_TRIANGLES, v_count, i_count, first.has };
		for (int k = 0; k < PORT_ARRAYS; k++)
			d.array[k] = array[k];
		d.index = index;
		port_gl_draw(real, d);
	} else if (draws)
		port_gl_draw(real, first);
	draws = 0;
}

void play_draw(char *p)
{
	const port_draw_t &d = *(port_draw_t *)p;
	if (joined.take(d))
		return;
	joined.flush();
	if (!joined.take(d))
		port_gl_draw(real, d);
}

int SDLCALL work(void *)
{
#ifdef __vita__
	vita_cores(true);
#endif
	for (int k = 0;; k = (k + 1) % BLOCKS) {
		SDL_WaitSemaphore(filled);
		block_t *b = &blocks[k];
		if (!b->used)  // port_gl_stop
			return 0;
		for (unsigned int at = 0; at < b->used;) {
			entry_t *e = (entry_t *)(b->data + at);
			if (e->play != play_draw)
				joined.flush();
			e->play((char *)(e + 1));
			at += e->size;
		}
		joined.flush();  // its data lie in this block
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

unsigned int whole(unsigned int size) { return (size + sizeof(entry_t) + 7) & ~7; }

void *enter(void (*play)(char *), unsigned int size)
{
	size = whole(size);
	if (blocks[writing].used + size > BLOCK)
		hand_over();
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

void job(void (*f)(int), int value, SDL_Semaphore *after)
{
	job_t *j = (job_t *)enter(play_job, sizeof(job_t));
	j->f = f;
	j->value = value;
	j->after = after;
}

void take_job(int on)
{
	taken = !context || SDL_GL_MakeCurrent(window, on ? context : 0);
	if (!taken)
		SDL_Log("GL thread: %s", SDL_GetError());
}

void take()
{
	if (ours)
		return;
	ours = true;
	window = SDL_GL_GetCurrentWindow();
	context = SDL_GL_GetCurrentContext();  // none on the Vita, where any thread may draw
	if (context)
		SDL_GL_MakeCurrent(window, 0);
	job(take_job, 1, 0);
}

void *call(void (*play)(char *), unsigned int size)
{
	take();
	return enter(play, size);
}

// A function of the table, written down. The arguments lie in values_t, and give() hands them to a function again.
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

template<class M, M member> struct call_t;
template<class R, class... A, R (PORT_GL_CALL *port_gl_t::*member)(A...)> struct call_t<R (PORT_GL_CALL *port_gl_t::*)(A...), member> {
	struct direct_t {
		answer_t<R> answer;
		void operator()(A... a) { answer.ask(real.*member, a...); }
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
#define CALL(name) call_t<decltype(&port_gl_t::name), &port_gl_t::name>

// These point to numbers, which are copied behind the arguments.
struct numbers_t {
	GLint place, count;
	unsigned char turned;
};

void play_matrix(char *p)
{
	numbers_t *n = (numbers_t *)p;
	real.UniformMatrix4fv(n->place, n->count, n->turned, (float *)(n + 1));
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
	real.Uniform4fv(n->place, n->count, (float *)(n + 1));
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
	real.DeleteTextures(n->count, (GLuint *)(n + 1));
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

void play_part(char *p)
{
	part_t *t = (part_t *)p;
	real.TexSubImage2D(GL_TEXTURE_2D, 0, t->x, t->y, t->width, t->height, GL_RGBA, GL_UNSIGNED_BYTE, t + 1);
}

void PORT_GL_CALL texture_part(GLuint target, GLint level, GLint x, GLint y, GLint width, GLint height, GLuint format, GLuint type, const void *data)
{
	Uint64 size = (Uint64)width * height * 4;
	if (target != GL_TEXTURE_2D || level || format != GL_RGBA || type != GL_UNSIGNED_BYTE || size > BLOCK / 4) {
		CALL(TexSubImage2D)::wait(target, level, x, y, width, height, format, type, data);
		return;
	}
	part_t *t = (part_t *)call(play_part, sizeof(part_t) + (unsigned int)size);
	t->x = x;
	t->y = y;
	t->width = width;
	t->height = height;
	SDL_memcpy(t + 1, data, (size_t)size);
}

// Everything that port_gl_thread has made, also if that was not all
void clean()
{
	SDL_Semaphore **all[] = { &filled, &empty, &done, &shown };
	for (SDL_Semaphore **s : all) {
		SDL_DestroySemaphore(*s);
		*s = 0;
	}
	for (block_t &b : blocks) {
		SDL_free(b.data);
		b.data = 0;
	}
	thread = 0;
}

bool start()
{
	filled = SDL_CreateSemaphore(0);
	empty = SDL_CreateSemaphore(BLOCKS - 1);
	done = SDL_CreateSemaphore(0);
	shown = SDL_CreateSemaphore(1);
	bool all = filled && empty && done && shown;
	for (block_t &b : blocks) {
		b.data = (char *)SDL_malloc(BLOCK);
		b.used = 0;
		all &= b.data != 0;
	}
	writing = 0;
	ours = false;
	if (!all)
		return false;
	SDL_PropertiesID p = SDL_CreateProperties();
	SDL_SetPointerProperty(p, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)work);
	SDL_SetStringProperty(p, SDL_PROP_THREAD_CREATE_NAME_STRING, "opengl");
	SDL_SetNumberProperty(p, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, 1 << 20);  // drivers compile shaders on it; the Vita gives only 64 KB
	thread = SDL_CreateThreadWithProperties(p);
	SDL_DestroyProperties(p);
	return thread != 0;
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
	if (!start()) {
		SDL_Log("GL thread: %s", SDL_GetError());
		clean();
		return false;
	}
	take();
	finish();
	if (!taken) {  // a driver that keeps the context to one thread
		port_gl_stop();
		return false;
	}
	real = *gl;
#define WAIT(result, name, args) \
	if (gl->name) \
		gl->name = CALL(name)::wait;
	PORT_GL_FUNCTIONS(WAIT) PORT_GL_FUNCTIONS_3(WAIT)
#undef WAIT
#define LATER(name) \
	if (gl->name) \
		gl->name = CALL(name)::later;
	LATER(ActiveTexture) LATER(BindBuffer) LATER(BindFramebuffer) LATER(BindTexture) LATER(BlendFunc) LATER(BlitFramebuffer) LATER(Clear) LATER(ClearColor)
	LATER(CullFace) LATER(DepthFunc) LATER(DepthMask) LATER(DepthRangef) LATER(Disable) LATER(DisableVertexAttribArray) LATER(DrawArrays) LATER(Enable)
	LATER(EnableVertexAttribArray) LATER(FramebufferTexture2D) LATER(GenerateMipmap) LATER(PolygonOffset) LATER(TexParameteri) LATER(Uniform1f) LATER(Uniform1i)
	LATER(Uniform4f) LATER(UseProgram) LATER(VertexAttrib4f) LATER(VertexAttribPointer) LATER(Viewport)
#undef LATER
	gl->UniformMatrix4fv = matrix;
	gl->Uniform4fv = vectors;
	gl->DeleteTextures = delete_textures;
	gl->TexSubImage2D = texture_part;
	return true;
}

void port_gl_draw(const port_gl_t &gl, const port_draw_t &d)
{
	for (int k = 0; k < PORT_ARRAYS; k++)
		if (d.has >> k & 1) {
			bool color = port_array_size[k] == 4;
			gl.VertexAttribPointer(k, color ? 4 : port_array_size[k] / 4, color ? GL_UNSIGNED_BYTE : GL_FLOAT, color, 0, d.array[k]);
		}
	if (!d.i_count)
		gl.DrawArrays(d.mode, 0, d.v_count);
	else if (gl.DrawRangeElements)  // tells the driver what it otherwise looks for in the indices
		gl.DrawRangeElements(d.mode, 0, d.v_count - 1, d.i_count, GL_UNSIGNED_SHORT, d.index);
	else
		gl.DrawElements(d.mode, d.i_count, GL_UNSIGNED_SHORT, d.index);
}

void port_gl_draw_later(const port_draw_t &d)
{
	unsigned int size = sizeof(d) + d.i_count * 2;
	for (int k = 0; k < PORT_ARRAYS; k++)
		if (d.has >> k & 1)
			size += d.v_count * port_array_size[k];
	if (whole(size) > BLOCK) {
		*(port_draw_t *)call(play_draw, sizeof(d)) = d;
		finish();
		return;
	}
	take();
	if (blocks[writing].used > ENOUGH)
		hand_over();
	port_draw_t *copy = (port_draw_t *)enter(play_draw, size);
	char *to = (char *)(copy + 1);
	*copy = d;
	for (int k = 0; k < PORT_ARRAYS; k++)
		if (d.has >> k & 1) {
			unsigned int bytes = d.v_count * port_array_size[k];
			copy->array[k] = SDL_memcpy(to, d.array[k], bytes);
			to += bytes;
		}
	if (d.i_count)
		copy->index = (unsigned short *)SDL_memcpy(to, d.index, d.i_count * 2);
}

void port_gl_release()
{
	if (!thread || !ours)
		return;
	job(take_job, 0, 0);
	finish();
	ours = false;
	if (context && !SDL_GL_MakeCurrent(window, context))
		SDL_Log("GL: %s", SDL_GetError());
}

void port_gl_stop()
{
	if (!thread)
		return;
	port_gl_release();
	if (blocks[writing].used)
		finish();
	SDL_SignalSemaphore(filled);  // an empty block is the end
	SDL_WaitThread(thread, 0);
	clean();
}

void port_gl_do(void (*f)(int), int value)
{
	if (!thread) {
		f(value);
		return;
	}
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
	take();
	job(f, value, shown);
	hand_over();
	SDL_WaitSemaphore(shown);
}
