// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_core.h"

extern "C" { struct HWND__ * (*core_create_context_window)(); }
extern "C" { struct HWND__ * (*core_create_context_gwindow)(); }
extern "C" { void (*core_destroy_context_gwindow)(struct HWND__ *); }

void core_if_init(void *handle)
{
	core_create_context_window = (struct HWND__ * (*)())GetProcAddress((HMODULE)handle, "core_create_context_window");
	core_create_context_gwindow = (struct HWND__ * (*)())GetProcAddress((HMODULE)handle, "core_create_context_gwindow");
	core_destroy_context_gwindow = (void (*)(struct HWND__ *))GetProcAddress((HMODULE)handle, "core_destroy_context_gwindow");
}
