// The queue of calls of OpenGL. render.cpp calls through a table of functions, and port_gl_queue puts others into it: they write the call down, and it is made later, in
// the same order. A call that answers something, or reads memory of which nobody knows how long it stays, waits until it is done. This gives two things that do not
// depend on each other:
// - Draws that follow each other with no other call between them have the same state, so they are written as one: most have a few triangles, and each costs the
//   driver as much as a large one. DUKEMP_JOIN=0 keeps them apart.
// - A second thread can make the calls. The driver of a small device takes a third of the time of the engine and more; there it works on another core while the
//   engine goes on. Off where the driver itself has such a thread (Windows, macOS, Linux on a PC). DUKEMP_THREAD=1 or 0 decides otherwise.
// See docs/ARCHITECTURE.md, "What it costs".
#include <stdlib.h>
#include <SDL3/SDL.h>
#include "gl_api.h"
#include "port.h"

void vita_cores(bool opengl);  // vita.cpp

namespace {

// Calls are played in blocks. What a call points to lies in the same block, so it is there when the call is made; what does not fit is waited for instead.
// The vertices of the draws have a place of their own: vertex n of the block is the n-th in each array, also in those that a draw does not use.
enum { BLOCKS = 6, BLOCK = 128 << 10, VERTICES = 4096, INDICES = VERTICES * 3, ENOUGH = 1024 };
struct block_t {
	char *data;
	unsigned int used;
	char *arrays;            // all of the first array, then all of the second one
	unsigned short *index;
	int v_room, i_room, v_used, i_used;
	unsigned int has;        // the arrays that were used
};
struct entry_t {
	void (*play)(char *values);
	unsigned int size;  // with this
};
struct draw_t {
	GLuint mode;
	unsigned int has;
	int v, v_count, i, i_count;  // the first and how many; no indices: i_count is 0
};

port_gl_t real;                  // the functions of the driver
bool buffers;                    // vertices have to lie in buffers of OpenGL, not in the memory of the engine
bool queued, joining;
block_t blocks[BLOCKS];          // only the first without the thread
int writing;
block_t *playing;
draw_t *open;                    // the last entry, if it is a draw that others may join
SDL_Thread *thread;
SDL_Semaphore *filled, *empty, *done, *shown;
bool ours;                       // the thread has the context
bool taken;                      // and could take it
SDL_Window *window;
SDL_GLContext context;

const unsigned int array_place[PORT_ARRAYS + 1] = { 0, 12, 24, 28, 36, 44, 52, 60 };  // times v_room; the last: of all

// OpenGL ES takes the arrays from the memory of the engine: the driver of an Adreno 750 sleeps about 0.9 ms in each glMapBufferRange. The other one has only
// buffers; they are filled once for a block.
void fill_buffers(const block_t *b)
{
	real.BufferData(GL_ARRAY_BUFFER, b->v_room * array_place[PORT_ARRAYS], 0, GL_STREAM_DRAW);
	char *to = (char *)real.MapBufferRange(GL_ARRAY_BUFFER, 0, b->v_room * array_place[PORT_ARRAYS], GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_RANGE_BIT | GL_MAP_UNSYNCHRONIZED_BIT);
	if (to) {
		for (int k = 0; k < PORT_ARRAYS; k++)
			if (b->has >> k & 1)
				SDL_memcpy(to + b->v_room * array_place[k], b->arrays + b->v_room * array_place[k], b->v_used * port_array_size[k]);
		real.UnmapBuffer(GL_ARRAY_BUFFER);
	}
	if (b->i_used)
		real.BufferData(GL_ELEMENT_ARRAY_BUFFER, b->i_used * 2, b->index, GL_STREAM_DRAW);
}

void play_draw(char *p)
{
	const draw_t &d = *(draw_t *)p;
	const block_t *b = playing;
	const char *arrays = buffers ? 0 : b->arrays;
	const unsigned short *index = (buffers ? 0 : b->index) + d.i;

	for (int k = 0; k < PORT_ARRAYS; k++)
		if (d.has >> k & 1) {
			bool color = port_array_size[k] == 4;
			real.VertexAttribPointer(k, color ? 4 : port_array_size[k] / 4, color ? GL_UNSIGNED_BYTE : GL_FLOAT, color, 0, arrays + b->v_room * array_place[k] + d.v * port_array_size[k]);
		}
	if (!d.i_count)
		real.DrawArrays(d.mode, 0, d.v_count);
	else if (real.DrawRangeElements)  // tells the driver what it otherwise looks for in the indices
		real.DrawRangeElements(d.mode, 0, d.v_count - 1, d.i_count, GL_UNSIGNED_SHORT, index);
	else
		real.DrawElements(d.mode, d.i_count, GL_UNSIGNED_SHORT, index);
}

void play(block_t *b)
{
	playing = b;
	if (buffers && b->v_used)
		fill_buffers(b);
	for (unsigned int at = 0; at < b->used;) {
		entry_t *e = (entry_t *)(b->data + at);
		e->play((char *)(e + 1));
		at += e->size;
	}
}

int SDLCALL work(void *)
{
#ifdef __vita__
	vita_cores(true);
#endif
	for (int k = 0;; k = (k + 1) % BLOCKS) {
		SDL_WaitSemaphore(filled);
		if (!blocks[k].used)  // port_gl_stop
			return 0;
		play(&blocks[k]);
		SDL_SignalSemaphore(empty);
	}
}

void hand_over()
{
	if (thread) {
		SDL_SignalSemaphore(filled);
		writing = (writing + 1) % BLOCKS;
		SDL_WaitSemaphore(empty);
	} else
		play(&blocks[writing]);
	block_t *b = &blocks[writing];
	b->used = b->v_used = b->i_used = b->has = 0;
	open = 0;
}

unsigned int whole(unsigned int size) { return (size + sizeof(entry_t) + 7) & ~7; }

void *enter(void (*play)(char *), unsigned int size)
{
	size = whole(size);
	if (blocks[writing].used + size > BLOCK)
		hand_over();
	open = 0;
	block_t *b = &blocks[writing];
	entry_t *e = (entry_t *)(b->data + b->used);
	e->play = play;
	e->size = size;
	b->used += size;
	return e + 1;
}

void signal_done(char *) { SDL_SignalSemaphore(done); }

// Until all calls are made
void finish()
{
	if (thread)
		enter(signal_done, 0);
	hand_over();
	if (thread)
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
	if (ours || !thread)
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

// Room for the vertices of a block; what lies there is lost
bool make_room(block_t *b, int vertices, int indices)
{
	SDL_free(b->arrays);
	SDL_free(b->index);
	b->arrays = (char *)SDL_malloc((size_t)vertices * array_place[PORT_ARRAYS]);
	b->index = (unsigned short *)SDL_malloc((size_t)indices * 2);
	b->v_room = vertices;
	b->i_room = indices;
	return b->arrays && b->index;
}

// Everything that port_gl_queue has made, also if that was not all
void clean()
{
	SDL_Semaphore **all[] = { &filled, &empty, &done, &shown };
	for (SDL_Semaphore **s : all) {
		if (*s)  // without the thread there were none, and SDL for Windows does not bear a 0 then
			SDL_DestroySemaphore(*s);
		*s = 0;
	}
	for (block_t &b : blocks) {
		SDL_free(b.data);
		SDL_free(b.arrays);
		SDL_free(b.index);
		SDL_zero(b);
	}
	thread = 0;
	open = 0;
	writing = 0;
	queued = ours = false;
}

bool make_blocks(int count)
{
	bool all = true;
	for (int k = 0; k < count; k++) {
		if (!blocks[k].data)
			blocks[k].data = (char *)SDL_malloc(BLOCK);
		all &= blocks[k].data && (blocks[k].arrays || make_room(&blocks[k], VERTICES, INDICES));
	}
	return all;
}

bool start_thread()
{
	filled = SDL_CreateSemaphore(0);
	empty = SDL_CreateSemaphore(BLOCKS - 1);
	done = SDL_CreateSemaphore(0);
	shown = SDL_CreateSemaphore(1);
	if (!filled || !empty || !done || !shown || !make_blocks(BLOCKS))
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

bool port_gl_queue(port_gl_t *gl, bool es)
{
	const char *wanted = SDL_getenv("DUKEMP_THREAD"), *join = SDL_getenv("DUKEMP_JOIN");
#ifdef __vita__
	bool on = !wanted || *wanted != '0';  // SDL does not know its three cores
#elif defined(__ANDROID__) || (defined(__linux__) && (defined(__arm__) || defined(__aarch64__)))  // the second: a Raspberry Pi, which has only OpenGL ES
	bool on = wanted ? *wanted != '0' : SDL_GetNumLogicalCPUCores() > 1;
#else
	bool on = wanted && *wanted == '1';
#endif
	real = *gl;
	buffers = !es;
	joining = !join || *join != '0';
	if (!make_blocks(1)) {
		clean();
		return false;
	}
	queued = true;
	if (buffers) {  // one of each kind, bound for good
		GLuint id[3];
		real.GenVertexArrays(1, &id[0]);
		real.BindVertexArray(id[0]);
		real.GenBuffers(2, &id[1]);
		real.BindBuffer(GL_ARRAY_BUFFER, id[1]);
		real.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, id[2]);
	}
	if (on) {
		if (start_thread()) {
			take();
			finish();
			if (!taken)  // a driver that keeps the context to one thread
				port_gl_stop();
		} else {
			SDL_Log("GL thread: %s", SDL_GetError());
			clean();
		}
		if (!queued)
			queued = make_blocks(1);
		if (!queued)
			return false;
	}
#define WAIT(result, name, args) \
	if (gl->name) \
		gl->name = CALL(name)::wait;
	PORT_GL_FUNCTIONS(WAIT) PORT_GL_FUNCTIONS_3(WAIT)
#undef WAIT
#define LATER(name) \
	if (gl->name) \
		gl->name = CALL(name)::later;
	LATER(ActiveTexture) LATER(BindFramebuffer) LATER(BindTexture) LATER(BlendFunc) LATER(BlitFramebuffer) LATER(Clear) LATER(ClearColor)
	LATER(CullFace) LATER(DepthFunc) LATER(DepthMask) LATER(DepthRangef) LATER(Disable) LATER(DisableVertexAttribArray) LATER(Enable)
	LATER(EnableVertexAttribArray) LATER(FramebufferTexture2D) LATER(GenerateMipmap) LATER(PolygonOffset) LATER(TexParameteri) LATER(Uniform1f) LATER(Uniform1i)
	LATER(Uniform4f) LATER(UseProgram) LATER(VertexAttrib4f) LATER(Viewport)
#undef LATER
	gl->UniformMatrix4fv = matrix;
	gl->Uniform4fv = vectors;
	gl->DeleteTextures = delete_textures;
	gl->TexSubImage2D = texture_part;
	return true;
}

bool port_gl_threaded() { return thread != 0; }

void port_gl_draw(GLuint mode, unsigned int has, int v_count, int i_count, port_draw_t *to)
{
	take();
	block_t *b = &blocks[writing];
	bool more = joining && open && mode == GL_TRIANGLES && open->mode == mode && open->has == has && !open->i_count == !i_count && open->v_count + v_count <= 0x10000;
	if (b->v_used + v_count > b->v_room || b->i_used + i_count > b->i_room ||
		!more && (b->used + whole(sizeof(draw_t)) > BLOCK || thread && b->v_used > ENOUGH)) {  // the thread need not wait for a full block
		hand_over();
		more = false;
	}
	if (v_count > blocks[writing].v_room || i_count > blocks[writing].i_room) {
		finish();
		b = &blocks[writing];
		if (!make_room(b, SDL_max(v_count, b->v_room), SDL_max(i_count, b->i_room)))
			abort();
	}
	b = &blocks[writing];
	if (!more) {
		open = 0;
		draw_t *d = (draw_t *)enter(play_draw, sizeof(draw_t));
		d->mode = mode;
		d->has = has;
		d->v = b->v_used;
		d->i = b->i_used;
		d->v_count = d->i_count = 0;
		open = d;
	}
	to->first = open->v_count;
	for (int k = 0; k < PORT_ARRAYS; k++)
		to->array[k] = b->arrays + b->v_room * array_place[k] + b->v_used * port_array_size[k];
	to->index = b->index + b->i_used;
	open->v_count += v_count;
	open->i_count += i_count;
	b->v_used += v_count;
	b->i_used += i_count;
	b->has |= has;
}

void port_gl_release()
{
	if (queued && !thread)
		finish();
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
	if (!thread) {
		if (queued)
			finish();
		clean();
		return;
	}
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
		if (queued)
			finish();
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
		if (queued)
			finish();
		f(value);
		return;
	}
	take();
	job(f, value, shown);
	hand_over();
	SDL_WaitSemaphore(shown);
}
