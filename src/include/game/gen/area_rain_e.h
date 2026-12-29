// area_rain: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_AREA_RAIN_E_H
#define GAME_AREA_RAIN_E_H
#include "game/gen/area_active_e.h"

static const char *classname_area_rain = "area_rain";	// a static object of the header: area_rain_e.cpp, particle_rain_e.cpp and game_dll.cpp hold copies in front of or behind the other header data (0x1673f0, 0x170a20, 0x170ac0)

class area_rain_e : public area_active_e {	// size 0xb08
public:
	int num_drops;	// 0xaf4
	int ramp_up;	// 0xaf8
	int ramp_down;	// 0xafc
	int speed;	// 0xb00
	bool field_b04;	// 0xb04
	area_rain_e();
	virtual ~area_rain_e();
	virtual evalue_def_t *get_evalue_root();
	virtual const char *get_classname();
	virtual const char *get_default_name() { return classname_area_rain; }
	virtual void c_handler();
	virtual void init();
	void spawn_rain();	// 0x9b620
	static evalue_def_t evd_num_drops, evd_ramp_up, evd_ramp_down, evd_direction, evd_speed;
	static evalue_def_t *last_evalue_def() { return &evd_speed; }
};

#endif
