// Compile-time shape of the original GL1 dispatch table. Xbox has no WGL;
// no handles/functions here manufacture a Win32 graphics context.
#ifndef DUKEMP_XBOX_GL_TYPES_H
#define DUKEMP_XBOX_GL_TYPES_H
typedef struct HDC__ *HDC;
typedef struct HGLRC__ *HGLRC;
typedef void (*PROC)();
typedef struct PIXELFORMATDESCRIPTOR PIXELFORMATDESCRIPTOR;
#endif
