// The light of a lamp on each vertex, LQ_VERTEX_EXACT of light_e::luminate, four vertices at a time: colour * intensity * dot(d, normal) / |d|^3, where d goes from
// the vertex to the lamp. It is the most expensive loop of the renderer. Elsewhere, and for lamps with negative values, the loop of the original does it.
#ifndef NEON_LIGHT_H
#define NEON_LIGHT_H
#if defined(__ARM_NEON)
#include <arm_neon.h>
#include <string.h>

static inline uint32x4_t neon_light4(const float *points, const float *normals, const vec3_t &pos, const vec3_t &scale, const vec3_t &rgb, float intensity)
{
	float32x4x3_t p = vld3q_f32(points), n = vld3q_f32(normals);
	float32x4_t x = vmulq_n_f32(vsubq_f32(vdupq_n_f32(pos[0]), p.val[0]), scale[0]);
	float32x4_t y = vmulq_n_f32(vsubq_f32(vdupq_n_f32(pos[1]), p.val[1]), scale[1]);
	float32x4_t z = vmulq_n_f32(vsubq_f32(vdupq_n_f32(pos[2]), p.val[2]), scale[2]);
	float32x4_t dot = vmlaq_f32(vmlaq_f32(vmulq_f32(x, n.val[0]), y, n.val[1]), z, n.val[2]);
	float32x4_t square = vmlaq_f32(vmlaq_f32(vmulq_f32(x, x), y, y), z, z);
	uint32x4_t lit = vcgtq_f32(dot, vdupq_n_f32(0.0f));
	float32x4_t r = vrsqrteq_f32(square);  // 1 / |d|, two steps make it as exact as a float is
	r = vmulq_f32(r, vrsqrtsq_f32(vmulq_f32(square, r), r));
	r = vmulq_f32(r, vrsqrtsq_f32(vmulq_f32(square, r), r));
	float32x4_t light = vmulq_f32(vmulq_n_f32(vmulq_f32(vmulq_f32(r, r), r), intensity), dot);
	const float32x4_t half = vdupq_n_f32(0.5f);
	const uint32x4_t most = vdupq_n_u32(255);
	uint32x4_t red = vminq_u32(vcvtq_u32_f32(vmlaq_n_f32(half, light, rgb[0])), most);
	uint32x4_t green = vminq_u32(vcvtq_u32_f32(vmlaq_n_f32(half, light, rgb[1])), most);
	uint32x4_t blue = vminq_u32(vcvtq_u32_f32(vmlaq_n_f32(half, light, rgb[2])), most);
	uint32x4_t color = vorrq_u32(vorrq_u32(red, vshlq_n_u32(green, 8)), vshlq_n_u32(blue, 16));
	return vorrq_u32(vandq_u32(color, lit), vdupq_n_u32(0xff000000));
}

static bool neon_light(unsigned long *dst, const unsigned long *add, const vec3_t *points, const vec3_t *normals, int count, const vec3_t &pos, vec3_t scale,
	const vec3_t &rgb, float intensity)
{
	if (!(rgb[0] >= 0.0f && rgb[1] >= 0.0f && rgb[2] >= 0.0f && intensity >= 0.0f))
		return false;
	if (compare_vpoint(scale, vec3_t(1.0f, 1.0f, 1.0f), 0.01f))
		scale.set(1.0f, 1.0f, 1.0f);
	const float *p = (const float *)points, *n = (const float *)normals;
	for (; count > 0; count -= 4, p += 12, n += 12, dst += 4) {
		float last_p[12] = {}, last_n[12] = {};
		uint32_t last[4] = {};
		int some = count < 4 ? count : 4;
		if (some < 4) {
			memcpy(last_p, p, some * 12);
			memcpy(last_n, n, some * 12);
			p = last_p;
			n = last_n;
		}
		uint32x4_t color = neon_light4(p, n, pos, scale, rgb, intensity);
		if (add) {
			memcpy(last, add, some * 4);
			color = vreinterpretq_u32_u8(vqaddq_u8(vreinterpretq_u8_u32(color), vreinterpretq_u8_u32(vld1q_u32(last))));
			add += 4;
		}
		vst1q_u32(last, color);
		memcpy(dst, last, some * 4);
	}
	return true;
}
#else
static inline bool neon_light(unsigned long *, const unsigned long *, const vec3_t *, const vec3_t *, int, const vec3_t &, const vec3_t &, const vec3_t &, float) { return false; }
#endif
#endif
