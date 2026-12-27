// Four numbers at a time, for every processor that the port is built for: GCC and Clang make NEON or SSE of these types themselves.
#ifndef VECTORS_H
#define VECTORS_H
typedef float float4 __attribute__((vector_size(16)));
typedef int int4 __attribute__((vector_size(16)));
typedef unsigned char byte16 __attribute__((vector_size(16)));
typedef unsigned short short8 __attribute__((vector_size(16)));

static inline float4 get3(const float *v)
{
	float4 r = { v[0], v[1], v[2], 0.0f };
	return r;
}

static inline void put3(float *to, float4 v)
{
	to[0] = v[0];
	to[1] = v[1];
	to[2] = v[2];
}

// Column by column: x, y, z of a point times the columns of a matrix
static inline float4 turn3(const float4 *column, const float *v) { return column[0] * v[0] + column[1] * v[1] + column[2] * v[2]; }

// x, y and z of four points that follow each other, and four square roots; ARM has instructions for that which no compiler finds by itself
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif
static inline void get_points(const float *v, float4 *r)
{
#ifdef __ARM_NEON
	float32x4x3_t p = vld3q_f32(v);
	r[0] = (float4)p.val[0];
	r[1] = (float4)p.val[1];
	r[2] = (float4)p.val[2];
#else
	for (int k = 0; k < 3; k++) {
		float4 f = { v[k], v[k + 3], v[k + 6], v[k + 9] };
		r[k] = f;
	}
#endif
}

static inline float4 roots(float4 v)
{
#ifdef __aarch64__
	return (float4)vsqrtq_f32((float32x4_t)v);
#else
	float4 r = { __builtin_sqrtf(v[0]), __builtin_sqrtf(v[1]), __builtin_sqrtf(v[2]), __builtin_sqrtf(v[3]) };
	return r;
#endif
}

// Four colors: the sum, where each part stops at 255, and the product divided by 256
static inline byte16 add_colors(byte16 a, byte16 b)
{
	byte16 sum = a + b;
	return sum | (byte16)(sum < a);
}

static inline byte16 scale_colors(byte16 a, byte16 b)
{
	short8 low = ((short8)a & 255) * ((short8)b & 255), high = ((short8)a >> 8) * ((short8)b >> 8);
	return (byte16)(low >> 8 | (high & 0xff00));
}
#endif
