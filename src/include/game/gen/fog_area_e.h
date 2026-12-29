// fog_area: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_FOG_AREA_E_H
#define GAME_FOG_AREA_E_H
#include "game/game.h"

class fog_area_e : public area_e {	// size 0xacc
public:
	float field_a88;	// 0xa88
	int fog_color;	// 0xa8c
	unsigned long field_a90;	// 0xa90
	bsp_entry_t *fog_volume;	// 0xa94
	vec4_t fog_plane;	// 0xa98: a plane
	float frequency;	// 0xaa8
	float amplitude;	// 0xaac
	float density;	// 0xab0
	vec4_t color;	// 0xab4
	float max_fog;	// 0xac4
	float fog_per_unit;	// 0xac8
	fog_area_e();
	virtual evalue_def_t *get_evalue_root();
	virtual const char *get_classname();
	virtual const char *get_default_name() { return "fog_area"; }
	virtual void handler();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual float inside_dist(const vec3_t &, const vec3_t &);
	virtual float inside_intensity(float);
	virtual unsigned long inside_color(float);
	virtual void transform(matrix_t *);
	virtual float calc_area_plane_fog(const vec3_t &pos, const vec4_t &plane);	// slot 110
	virtual float calc_plane_fog(const vec3_t &pos, const vec4_t &plane);	// slot 111
	static evalue_def_t evd_color, evd_frequency, evd_amplitude, evd_density, evd_max_fog;
	static evalue_def_t *last_evalue_def() { return &evd_max_fog; }
};

#endif
