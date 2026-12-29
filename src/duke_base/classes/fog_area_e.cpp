// Names: see the header.
#include "game/gen/fog_area_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include "p3/p3_asm.h"
#include <math.h>

static const float def_frequency = 4.0f;
static const float def_amplitude = 0.05f;
static const float def_density = 1.0f;
static const float def_max_fog = 1.0f;
static vec4_t def_color(128.0f, 128.0f, 128.0f, 0.0f);

evalue_def_t fog_area_e::evd_color = { &area_e::evd_resource, "color", 0, &def_color, ET_COLOR, 0x0, 16, -1, offsetof(fog_area_e, color), -1, -1, 0, ME_POINT, 0 };
evalue_def_t fog_area_e::evd_frequency = { &fog_area_e::evd_color, "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, offsetof(fog_area_e, frequency), -1, -1, 0, ME_REAL, 0 };
evalue_def_t fog_area_e::evd_amplitude = { &fog_area_e::evd_frequency, "amplitude", 0, &def_amplitude, ET_REAL, 0x0, 4, -1, offsetof(fog_area_e, amplitude), -1, -1, 0, ME_REAL, 0 };
evalue_def_t fog_area_e::evd_density = { &fog_area_e::evd_amplitude, "density", 0, &def_density, ET_REAL, 0x0, 4, -1, offsetof(fog_area_e, density), -1, -1, 0, ME_REAL, 0 };
evalue_def_t fog_area_e::evd_max_fog = { &fog_area_e::evd_density, "max_fog", 0, &def_max_fog, ET_REAL, 0x0, 4, -1, offsetof(fog_area_e, max_fog), -1, -1, 0, ME_REAL, 0 };

fog_area_e::fog_area_e()
{
	color = def_color;
	density = def_density;
	amplitude = def_amplitude;
	frequency = def_frequency;
	max_fog = def_max_fog;
	unk_a84 = 1;
	fog_volume = 0;
	mass.physics = 0;
	field_a88 = max_fog;
	run_level = 1;
}

void fog_area_e::draw(const vec3_t &camera)
{
}

evalue_def_t *fog_area_e::get_evalue_root()
{
	return &evd_max_fog;
}

const char *fog_area_e::get_classname()
{
	return "fog_area";
}

void fog_area_e::init()
{
	object_e::init();
}

// name ours
inline unsigned long pack_color(float r, float g, float b)
{
	int ir = round_int(r);
	int ig = round_int(g);
	int ib = round_int(b);
	return (((0xffffff00 | ib) << 8 | ig) << 8) | ir;
}

void fog_area_e::handler()
{
	float time = (float)server->loc_time;
	area_e::handler();
	float intensity;
	if (amplitude != 0.0f && frequency != 0.0f) {
		double d = sin(time * frequency) * amplitude + density;
		intensity = V_MAX(0.0f, V_MIN(1.0f, d));
	} else {
		intensity = V_MAX(0.0f, V_MIN(1.0f, density));
	}
	field_a88 = max_fog;
	fog_per_unit = intensity * (1.0f / 255.0f);
	fog_color = pack_color(color[0], color[1], color[2]);
	field_a90 = pack_color(color[0], color[1], color[2]);
}

float fog_area_e::inside_dist(const vec3_t &from, const vec3_t &to)
{
	if (fog_volume) {
		return area_dist(fog_volume, from, to);
	} else {
		return 0.0f;
	}
}

unsigned long fog_area_e::inside_color(float dist)
{
	return fog_color;
}

float fog_area_e::inside_intensity(float dist)
{
	if (0.0f > (dist * fog_per_unit)) {
		return 0.0f;
	} else {
		return (dist * fog_per_unit);
	}
}

float fog_area_e::calc_area_plane_fog(const vec3_t &pos, const vec4_t &plane)
{
	float d = vec3_dot(pos, fog_plane) - fog_plane[3];
	if (d < 0.0f)
		return 0.3f;
	return d * 0.002f + 0.3f;
}

float fog_area_e::calc_plane_fog(const vec3_t &pos, const vec4_t &plane)
{
	return (vec3_dot(pos, plane) - plane[3]) * 0.002f + 0.3f;
}

void fog_area_e::transform(matrix_t *m)
{
	if (fog_volume) {
		area_transform(fog_volume, m);
	}
}
