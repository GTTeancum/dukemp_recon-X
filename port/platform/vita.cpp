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

// OpenGL (gl_thread.cpp) has one of the three cores for programs, the engine and the sound the others: a thread begins with the cores of the one that made it.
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

void *port_gl_proc(const char *name) { return vglGetProcAddress(name); }
#endif
