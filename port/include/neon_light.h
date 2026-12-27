// The loops for the light of a lamp on a mesh that the game uses, four vertices at a time: by the direction of each normal (LQ_VERTEX_APPROX of light_e, and the sun)
// or by the distance alone (LQ_MESH_CENTER). They were the most expensive ones of the renderer. false: the loop of the original has to do it.
#ifndef NEON_LIGHT_H
#define NEON_LIGHT_H
#if defined(__ARM_NEON)
#include <arm_neon.h>

static inline void neon_put_light(unsigned long *out, float32x4_t light, const vec3_t &rgb, int count)
{
	const float32x4_t half = vdupq_n_f32(0.5f);
	const uint32x4_t most = vdupq_n_u32(255);
	uint32x4_t c = vdupq_n_u32(0xff000000);  // what is negative becomes 0
	c = vorrq_u32(c, vminq_u32(vcvtq_u32_f32(vmlaq_n_f32(half, light, rgb[0])), most));
	c = vorrq_u32(c, vshlq_n_u32(vminq_u32(vcvtq_u32_f32(vmlaq_n_f32(half, light, rgb[1])), most), 8));
	c = vorrq_u32(c, vshlq_n_u32(vminq_u32(vcvtq_u32_f32(vmlaq_n_f32(half, light, rgb[2])), most), 16));
	if (count >= 4) {
		vst1q_u32((uint32_t *)out, c);
		return;
	}
	uint32_t last[4];
	vst1q_u32(last, c);
	for (int i = 0; i < count; i++)
		out[i] = last[i];
}

static inline float32x4x3_t neon_get_vec3(const vec3_t *v, int count)
{
	if (count >= 4)
		return vld3q_f32((const float *)v);
	vec3_t last[4] = { v[0], v[count > 1 ? 1 : 0], v[count - 1], v[count - 1] };
	return vld3q_f32((const float *)last);
}

static inline bool neon_light_far(unsigned long *out, const vec3_t *normals, int count, const vec3_t &d, const vec3_t &rgb)
{
	if (!(rgb[0] >= 0.0f && rgb[1] >= 0.0f && rgb[2] >= 0.0f))
		return false;
	for (; count > 0; count -= 4, out += 4, normals += 4) {
		float32x4x3_t n = neon_get_vec3(normals, count);
		neon_put_light(out, vmlaq_n_f32(vmlaq_n_f32(vmulq_n_f32(n.val[0], d[0]), n.val[1], d[1]), n.val[2], d[2]), rgb, count);
	}
	return true;
}

static inline bool neon_light_near(unsigned long *out, const vec3_t *points, int count, const vec3_t &pos, const vec3_t &scale, const vec3_t &rgb, float intensity)
{
	if (!(rgb[0] >= 0.0f && rgb[1] >= 0.0f && rgb[2] >= 0.0f && intensity >= 0.0f))
		return false;
	for (; count > 0; count -= 4, out += 4, points += 4) {
		float32x4x3_t p = neon_get_vec3(points, count);
		float32x4_t x = vmulq_n_f32(vsubq_f32(vdupq_n_f32(pos[0]), p.val[0]), scale[0]);
		float32x4_t y = vmulq_n_f32(vsubq_f32(vdupq_n_f32(pos[1]), p.val[1]), scale[1]);
		float32x4_t z = vmulq_n_f32(vsubq_f32(vdupq_n_f32(pos[2]), p.val[2]), scale[2]);
		float32x4_t square = vmlaq_f32(vmlaq_f32(vmulq_f32(x, x), y, y), z, z);
		float32x4_t r = vreinterpretq_f32_s32(vsubq_s32(vdupq_n_s32(0x7f000000), vreinterpretq_s32_f32(square)));  // fast_recip
		r = vmulq_f32(vsubq_f32(vdupq_n_f32(2.0f), vmulq_f32(r, square)), r);
		neon_put_light(out, vmulq_n_f32(r, intensity), rgb, count);
	}
	return true;
}

// The sum of two colors, each part up to 255; gives how many it has done.
static inline unsigned int neon_add_colors(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
{
	unsigned int i = 0;
	for (; i + 4 <= n; i += 4)
		vst1q_u8((uint8_t *)(d + i), vqaddq_u8(vld1q_u8((const uint8_t *)(a + i)), vld1q_u8((const uint8_t *)(b + i))));
	return i;
}

// The product of two colors, each part divided by 256
static inline unsigned int neon_scale_colors(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
{
	unsigned int i = 0;
	for (; i + 4 <= n; i += 4) {
		uint8x16_t x = vld1q_u8((const uint8_t *)(a + i)), y = vld1q_u8((const uint8_t *)(b + i));
		vst1q_u8((uint8_t *)(d + i), vcombine_u8(vshrn_n_u16(vmull_u8(vget_low_u8(x), vget_low_u8(y)), 8), vshrn_n_u16(vmull_u8(vget_high_u8(x), vget_high_u8(y)), 8)));
	}
	return i;
}
#else
static inline unsigned int neon_scale_colors(unsigned long *, const unsigned long *, const unsigned long *, unsigned int) { return 0; }
static inline unsigned int neon_add_colors(unsigned long *, const unsigned long *, const unsigned long *, unsigned int) { return 0; }
static inline bool neon_light_far(unsigned long *, const vec3_t *, int, const vec3_t &, const vec3_t &) { return false; }
static inline bool neon_light_near(unsigned long *, const vec3_t *, int, const vec3_t &, const vec3_t &, const vec3_t &, float) { return false; }
#endif
#endif
