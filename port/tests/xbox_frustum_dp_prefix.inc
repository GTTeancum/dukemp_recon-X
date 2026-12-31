#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#define P3_API
#ifndef _WIN32
#define __declspec(x)
#define __fastcall
#define __cdecl
#endif
#define __min(a,b) ((a)<(b)?(a):(b))
#define __max(a,b) ((a)>(b)?(a):(b))
enum room_type_t { room_type_t_port_first=0,room_type_t_port_last=0x7fffffff };
#include "p3/p3_math.h"
typedef bool uchar_or_bool;
typedef char exact_vec3_size[sizeof(vec3_t)==12?1:-1];
typedef char exact_vec4_size[sizeof(vec4_t)==16?1:-1];
static bool dirty;
static unsigned num_planes,refreshes;
static vec4_t planes[7],pending[7];
static const float (*port_frustum)[4];
static float marker[1][4];
// Synthetic dirty-path model only. Real matrix/frustum creation is not
// part of this isolated test and unchanged in the production source.
static void update_frustum(){
    ++refreshes;
    for(unsigned i=0;i<7;++i)planes[i]=pending[i];
    num_planes=6;dirty=false;
}
#ifndef DUKEMP_XBOX
#define DUKEMP_XBOX 1
#endif
