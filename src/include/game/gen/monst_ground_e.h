// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_GROUND_E_H
#define GAME_MONST_GROUND_E_H
#include "game/gen/monst_base_e.h"

class monst_ground_e : public monst_base_e {	// size 0xee0
public:
	monst_ground_e();
	virtual ~monst_ground_e();
	virtual bool has_reached_point(const vec3_t *point);
	virtual void set_destination(const vec3_t &point);
	virtual void set_travel_velocity(float speed);
	virtual vec3_t choose_patrol_point(int index);
	virtual void strike_melee();
};

#endif
