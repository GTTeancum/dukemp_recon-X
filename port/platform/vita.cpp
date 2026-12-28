// PlayStation Vita: memory, clock rates, and OpenGL ES 2.0 by vitaGL, which stands in for the driver that SDL has nowhere to get from. See port.h, docs/PLATFORMS.md.
#ifdef __vita__
#include <SDL3/SDL.h>
#include <psp2/kernel/cpu.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <vitaGL.h>
#include "port.h"

// The C library reads these before main. What malloc does not get is for the textures, together with the 128 MB of the graphics chip.
extern "C" {
unsigned int _newlib_heap_size_user = 128 << 20;  // four levels: at most 91 MB
unsigned int sceUserMainThreadStackSize = 2 << 20;
}

// OpenGL (gl_queue.cpp) has one of the three cores for programs, the engine and the sound the others: a thread begins with the cores of the one that made it.
void vita_cores(bool opengl) { sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), opengl ? SCE_KERNEL_CPU_MASK_USER_1 : SCE_KERNEL_CPU_MASK_USER_0 | SCE_KERNEL_CPU_MASK_USER_2); }

// The shaders are compiled on the console by a library of Sony that every owner takes out of his own system; without it vitaGL would only stop.
bool vita_start()
{
	vita_cores(false);
	scePowerSetArmClockFrequency(444);
	scePowerSetBusClockFrequency(222);
	scePowerSetGpuClockFrequency(222);
	scePowerSetGpuXbarClockFrequency(166);
	if (SDL_GetPathInfo("ur0:data/libshacccg.suprx", 0) || SDL_GetPathInfo("ur0:data/external/libshacccg.suprx", 0))
		return true;
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Duke Nukem: Manhattan Project", "ur0:data/libshacccg.suprx is missing.\n\nHomebrew with OpenGL needs it. Install it first, for example with the homebrew ShaRKBR33D.", 0);
	return false;
}

void vita_gl_open(int width, int height)
{
	static bool open;
	if (!open)
		vglInitExtended(0, width, height, 16 << 20, SCE_GXM_MULTISAMPLE_NONE);  // 16 MB stay free for threads and sound
	open = true;  // for good: vitaGL cannot be opened twice, and the engine gives back what it has made
}

void vita_gl_swap(bool sync)
{
	static int last = -1;
	if (sync != last)
		vglWaitVblankStart(sync);
	last = sync;
	vglSwapBuffers(GL_FALSE);
	sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
}

// vitaGL gives a texture that changes while the graphics chip may still draw with it new memory, and copies all of it there from the old one. Programs read that memory
// very slowly, and a lamp that flickers changes 10 x 38 pixels of a light map of 256 x 256 in every picture. So such a texture has a copy in the memory of the program, and
// is given whole from there. This is the glTexSubImage2D that the renderer gets.
static unsigned char *copies[16384];  // by name: vitaGL has no more

static void texture_part(GLenum target, GLint level, GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, const void *data)
{
	const SceGxmTexture *t = vglGetGxmTexture(target);
	GLint id = 0;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &id);
	int width = sceGxmTextureGetWidth(t), height = sceGxmTextureGetHeight(t);
	bool whole = w == width && h == height;
	unsigned char *&copy = copies[id];
	bool plain = !level && sceGxmTextureGetMipmapCount(t) <= 1 && format == GL_RGBA && type == GL_UNSIGNED_BYTE;
	if (plain && !whole && !copy && (copy = (unsigned char *)SDL_malloc(width * height * 4)))
		for (int v = 0; v < height; v++)
			SDL_memcpy(copy + v * width * 4, (const unsigned char *)vglGetTexDataPointer(target) + v * ((width + 7) & ~7) * 4, width * 4);
	if (!plain || !whole && !copy) {
		glTexSubImage2D(target, level, x, y, w, h, format, type, data);
		return;
	}
	if (copy)
		for (int v = 0; v < h; v++)
			SDL_memcpy(copy + ((y + v) * width + x) * 4, (const unsigned char *)data + v * w * 4, w * 4);
	glTexImage2D(target, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, copy ? copy : data);
}

static void drop_copy(GLuint id)
{
	SDL_free(copies[id]);
	copies[id] = 0;
}

static void texture_whole(GLenum target, GLint level, GLint inside, GLsizei w, GLsizei h, GLint border, GLenum format, GLenum type, const void *data)
{
	GLint id = 0;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &id);
	if (!level)  // the copy is of the picture before
		drop_copy(id);
	glTexImage2D(target, level, inside, w, h, border, format, type, data);
}

// See port_gl_idle_part
void vita_idle_part(int x, int y, int w, int h, const void *data)
{
	GLint id = 0;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &id);
	drop_copy(id);
	int width = (sceGxmTextureGetWidth(vglGetGxmTexture(GL_TEXTURE_2D)) + 7) & ~7;
	unsigned char *to = (unsigned char *)vglGetTexDataPointer(GL_TEXTURE_2D);
	for (int v = 0; v < h; v++)
		SDL_memcpy(to + ((y + v) * width + x) * 4, (const unsigned char *)data + v * w * 4, w * 4);
}

static void delete_textures(GLsizei count, const GLuint *id)
{
	for (int k = 0; k < count; k++)
		drop_copy(id[k]);
	glDeleteTextures(count, id);
}

void *port_gl_proc(const char *name)
{
	if (!SDL_strcmp(name, "glTexSubImage2D"))
		return (void *)texture_part;
	if (!SDL_strcmp(name, "glTexImage2D"))
		return (void *)texture_whole;
	return !SDL_strcmp(name, "glDeleteTextures") ? (void *)delete_textures : vglGetProcAddress(name);
}
#endif
