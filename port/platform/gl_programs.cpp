// The programs of OpenGL belong to whoever makes the calls (gl_queue.cpp: the thread for OpenGL, if there is one). Compiling one takes 10 to 40 ms on a small device,
// and asking for the places of its uniforms would hold up the engine too; here it is one order for all of it, and nobody waits for an answer. The engine knows
// a program by a number that it gives, and a uniform by port_uniform_t.
#include <SDL3/SDL.h>
#include "gl_api.h"
#include "port.h"

static port_gl_t gl;  // of the driver
static const char *const names[PU_NUMBER] = {
	"projection", "modelview", "alpha_ref", "fog", "fog_color", "matrix0", "matrix1", "matrix2", "matrix3", "bias0", "bias1", "bias2", "bias3", "gamma", "alpha", "strokes", "look",
};
struct program_t {
	GLuint id;
	GLint place[PU_NUMBER];
};
static program_t programs[PORT_PROGRAMS];
static program_t *now;
static char problem[1024];
static SDL_AtomicInt problems;

// The shaders are written once. IN, OUT, TEXTURE, TEXTURE_PROJ and RESULT stand for what the language of ES 2.0 has other words for; what it does not have at all
// they do without: gl_VertexID, matrices made of others, inverse(), loops without a fixed end. FINE is for places in a texture and distances; colors do with less,
// and the small graphics chips are much faster then.
static const char *const heads[3][2] = {
	{ "#version 330 core\n#define IN in\n#define OUT out\n", "#version 330 core\n#define FINE\n#define IN in\nout vec4 result;\n#define RESULT result\n#define TEXTURE texture\n#define TEXTURE_PROJ textureProj\n" },
	{ "#version 300 es\nprecision highp float;\n#define IN in\n#define OUT out\n",
		"#version 300 es\nprecision mediump float;\n#define FINE highp\n#define IN in\nout vec4 result;\n#define RESULT result\n#define TEXTURE texture\n#define TEXTURE_PROJ textureProj\n" },
	// highp is optional for the second kind of shader there
	{ "#version 100\nprecision highp float;\n#define IN attribute\n#define OUT varying\n",
		"#version 100\nprecision mediump float;\n#ifdef GL_FRAGMENT_PRECISION_HIGH\n#define FINE highp\n#else\n#define FINE\n#endif\n#define IN varying\n#define RESULT gl_FragColor\n#define TEXTURE texture2D\n#define TEXTURE_PROJ texture2DProj\n" },
};

void port_program_make(GLuint number, port_gl_kind_t kind, const char *vertex, const char *fragment)
{
	port_trace_t trace("make a program", PT_WORK, (int)number);
	program_t *p = &programs[number];
	char log[900];
	GLint ok;

	p->id = gl.CreateProgram();
	for (int k = 0; k < 2; k++) {
		const char *text[2] = { heads[kind][k], k ? fragment : vertex };
		GLuint s = gl.CreateShader(k ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
		gl.ShaderSource(s, 2, text, 0);
		gl.CompileShader(s);
		gl.GetShaderiv(s, GL_COMPILE_STATUS, &ok);
		if (!ok && !SDL_GetAtomicInt(&problems)) {
			gl.GetShaderInfoLog(s, sizeof(log), 0, log);
			SDL_snprintf(problem, sizeof(problem), "shader of program %u: %s", number, log);
			SDL_SetAtomicInt(&problems, 1);
		}
		gl.AttachShader(p->id, s);
		gl.DeleteShader(s);
	}
	static const char *const arrays[PORT_ARRAYS] = { "position", "normal", "color", "tc0", "tc1", "tc2", "tc3" };
	for (int k = 0; k < PORT_ARRAYS; k++)
		gl.BindAttribLocation(p->id, k, arrays[k]);
	gl.LinkProgram(p->id);
	gl.GetProgramiv(p->id, GL_LINK_STATUS, &ok);
	if (!ok && !SDL_GetAtomicInt(&problems)) {
		gl.GetProgramInfoLog(p->id, sizeof(log), 0, log);
		SDL_snprintf(problem, sizeof(problem), "program %u: %s", number, log);
		SDL_SetAtomicInt(&problems, 1);
	}
	for (int k = 0; k < PU_NUMBER; k++)
		p->place[k] = gl.GetUniformLocation(p->id, names[k]);
	gl.UseProgram(p->id);
	for (int k = 0; k < 4; k++) {  // map0 is the texture of the first unit, and so on; alone it is map, which begins with that
		char map[8] = { 'm', 'a', 'p', (char)('0' + k) };
		GLint place = gl.GetUniformLocation(p->id, map);
		if (place >= 0)
			gl.Uniform1i(place, k);
	}
	gl.UseProgram(now ? now->id : 0);
}

static void PORT_GL_CALL use(GLuint number)
{
	now = &programs[number];
	gl.UseProgram(now->id);
}

static void PORT_GL_CALL remove(GLuint number)
{
	gl.DeleteProgram(programs[number].id);
	programs[number].id = 0;
}

static void PORT_GL_CALL uniform1(GLint k, float x) { gl.Uniform1f(now->place[k], x); }
static void PORT_GL_CALL uniform4(GLint k, float x, float y, float z, float w) { gl.Uniform4f(now->place[k], x, y, z, w); }
static void PORT_GL_CALL uniform4s(GLint k, GLint count, const float *v) { gl.Uniform4fv(now->place[k], count, v); }
static void PORT_GL_CALL uniform_matrix(GLint k, GLint count, unsigned char turned, const float *m) { gl.UniformMatrix4fv(now->place[k], count, turned, m); }

void port_programs(port_gl_t *table)
{
	gl = *table;
	now = 0;
	SDL_zeroa(programs);
	table->UseProgram = use;
	table->DeleteProgram = remove;
	table->Uniform1f = uniform1;
	table->Uniform4f = uniform4;
	table->Uniform4fv = uniform4s;
	table->UniformMatrix4fv = uniform_matrix;
}

const char *port_gl_problem()
{
	static char copy[sizeof(problem)];
	if (!SDL_GetAtomicInt(&problems))
		return 0;
	SDL_strlcpy(copy, problem, sizeof(copy));
	SDL_SetAtomicInt(&problems, 0);
	return copy;
}
