// bobber: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_BOBBER_E_H
#define GAME_BOBBER_E_H
#include "game/gen/map_object_e.h"

extern const char *classname_bobber;

class bobber_e : public map_object_e {	// size 0xb98
public:
	vec3_t start_position;	// 0xb08
	vec3_t start_rotation;	// 0xb14
	float frequency;	// 0xb20
	float amplitude;	// 0xb24
	float phase;	// 0xb28
	bool start_active;	// 0xb2c
	pin_t active;	// 0xb30
	bobber_e();
	virtual ~bobber_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	virtual const char *get_classname() { return classname_bobber; }
	virtual const char *get_default_name() { return classname_bobber; }
	virtual void handler();
	virtual void init();
	virtual void draw(const vec3_t &);
	static evalue_def_t evd_frequency, evd_amplitude, evd_phase, evd_start_active, evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
