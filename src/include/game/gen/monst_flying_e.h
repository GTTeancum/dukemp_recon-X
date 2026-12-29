// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_FLYING_E_H
#define GAME_MONST_FLYING_E_H
#include "game/gen/monst_base_e.h"

class monst_flying_e : public monst_base_e {	// size 0xef0
public:
	vec3_t rotation;	// 0xee0, direction of flight
	bool yaw_only;	// 0xeec, turns only around the vertical axis
	monst_flying_e();
	virtual ~monst_flying_e();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void handle_net_message(unsigned char message);
	virtual void send_animation_state();
	virtual void finish_turn();
	virtual bool has_reached_point(const vec3_t *point);
	virtual void set_destination(const vec3_t &point);
	virtual void set_travel_velocity(float speed);
	virtual vec3_t choose_patrol_point(int index);
	virtual void set_vertical_velocity(float speed);	// slot 214
	virtual void set_forward_up_velocity(float forward, float up);	// slot 215
};

#endif
