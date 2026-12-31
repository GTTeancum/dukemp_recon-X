#ifndef DUKE_FRUSTUM_NATIVE_VECTORS_H
#define DUKE_FRUSTUM_NATIVE_VECTORS_H
#include <stdint.h>
#include <math.h>
#define P3_API
#ifndef __min
#define __min(a,b) ((a)<(b)?(a):(b))
#define __max(a,b) ((a)>(b)?(a):(b))
#endif
enum room_type_t { room_type_t_port_first=0,room_type_t_port_last=0x7fffffff };
#include "p3/p3_math.h"
typedef bool uchar_or_bool;
typedef char exact_vec3_size[sizeof(vec3_t)==12?1:-1];
typedef char exact_vec4_size[sizeof(vec4_t)==16?1:-1];
#endif
