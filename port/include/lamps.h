// The loops of light_e and sun_light_e over the vertices of a mesh, four vertices at a time. The same sums in the same order as in the original, so the same colors:
// "run.py mods" compares them (DUKEMP_PLAIN). Which lamps shine, in which order, and how their light is added stays with the engine, and other kinds of lamps have
// their own loops. false: numbers that these do not take (a lamp that takes light away); the loop of the original does it.
#ifndef LAMPS_H
#define LAMPS_H
#include <string.h>
#include "p3/p3_math.h"
#include "vectors.h"

enum shine_t { SHINE_DIRECTION, SHINE_SUN, SHINE_EXACT, SHINE_DISTANCE };  // SHINE_SUN: a direction as well, but too much of a color runs into the next one

template<shine_t how> static void shine_all(unsigned long *out, const unsigned long *add, const vec3_t *points, const vec3_t *normals, int count, const vec3_t &at,
	const vec3_t &scale, const vec3_t &rgb, float intensity)
{
	const float4 none = { 0.0f, 0.0f, 0.0f, 0.0f }, most = none + 255.0f, whole = none + 12582912.0f;  // whole: a number added to it is rounded, half to even
	const int4 full = { -1, -1, -1, -1 };

	for (int i = 0; i < count; i += 4) {
		const vec3_t *p = points + i, *n = normals + i;
		vec3_t last[2][4];
		int left = count - i;
		if (left < 4) {  // behind the last vertex nothing may be read
			memset(last, 0, sizeof(last));
			if (how == SHINE_EXACT || how == SHINE_DISTANCE)
				memcpy(last[0], p, left * sizeof(vec3_t));
			if (how != SHINE_DISTANCE)
				memcpy(last[1], n, left * sizeof(vec3_t));
			p = last[0];
			n = last[1];
		}
		float4 l, d[3], normal[3];
		if (how != SHINE_DISTANCE)
			get_points((const float *)n, normal);
		if (how == SHINE_EXACT || how == SHINE_DISTANCE) {
			get_points((const float *)p, d);
			for (int k = 0; k < 3; k++)
				d[k] = (at[k] - d[k]) * scale[k];
			float4 square = d[0] * d[0] + d[1] * d[1] + d[2] * d[2], r;
			if (how == SHINE_DISTANCE) {  // fast_recip
				r = (float4)(0x7f000000 - (int4)square);
				l = (2.0f - r * square) * r * intensity;
			} else {
				float4 dot = d[0] * normal[0] + d[1] * normal[1] + d[2] * normal[2];
				r = 1.0f / square;
				l = r * intensity * (roots(r) * dot);
				l = (float4)((int4)l & (dot > none));
			}
		} else {
			l = at[0] * normal[0] + at[1] * normal[1] + at[2] * normal[2];
			l = (float4)((int4)l & (l > none));
		}
		int4 color = full << 24;
		for (int k = 0; k < 3; k++) {
			float4 part = l * rgb[k];
			if (how != SHINE_SUN) {
				int4 less = part <= most;  // not so for what is no number: 255 as well
				part = (float4)(((int4)part & less) | ((int4)most & ~less));
			}
			color |= ((int4)(part + whole) - (int4)whole) << 8 * k;
		}
		if (left > 3) {
			if (add) {
				byte16 before;
				memcpy(&before, &add[i], sizeof(before));
				color = (int4)add_colors(before, (byte16)color);
			}
			memcpy(&out[i], &color, sizeof(color));
		} else {
			int4 before = full ^ full;
			for (int k = 0; add && k < left; k++)
				before[k] = add[i + k];
			color = (int4)add_colors(before, (byte16)color);
			for (int k = 0; k < left; k++)
				out[i + k] = color[k];
		}
	}
}

static bool shine_takes(const vec3_t &rgb, float intensity) { return !port_plain && rgb[0] >= 0.0f && rgb[1] >= 0.0f && rgb[2] >= 0.0f && intensity >= 0.0f; }

// light_e: what follows when position, scale and color of the lamp are known
static bool shine(unsigned long *out, const unsigned long *add, const vec3_t *points, const vec3_t *normals, int count, const vec3_t &pos, const vec3_t &center, vec3_t scale,
	vec3_t rgb, float intensity, light_qual_t quality)
{
	if (!shine_takes(rgb, intensity))
		return false;
	if (quality == LQ_VERTEX_APPROX) {
		vec3_t d;
		d.subm(pos, center);
		d *= scale;
		float r = 1.0f / d.length_squared(), l = r;
		l *= intensity;
		l *= __builtin_sqrtf(r);
		rgb.mul(l);
		shine_all<SHINE_DIRECTION>(out, add, points, normals, count, d, scale, rgb, intensity);
	} else if (quality == LQ_VERTEX_EXACT) {
		if (compare_vpoint(scale, vec3_t(1.0f, 1.0f, 1.0f), 0.01f))
			scale.set(1.0f, 1.0f, 1.0f);
		shine_all<SHINE_EXACT>(out, add, points, normals, count, pos, scale, rgb, intensity);
	} else
		shine_all<SHINE_DISTANCE>(out, add, points, normals, count, pos, scale, rgb, intensity);
	return true;
}

static bool shine_sun(unsigned long *out, const unsigned long *add, const vec3_t *normals, int count, const vec3_t &light, const vec3_t &rgb)
{
	if (!shine_takes(rgb, 1.0f) || rgb[0] > 1000.0f || rgb[1] > 1000.0f || rgb[2] > 1000.0f)
		return false;
	shine_all<SHINE_SUN>(out, add, 0, normals, count, light, light, rgb, 1.0f);
	return true;
}
#endif
