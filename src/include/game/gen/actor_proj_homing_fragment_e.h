// actor_proj_homing_fragment: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_PROJ_HOMING_FRAGMENT_E_H
#define GAME_ACTOR_PROJ_HOMING_FRAGMENT_E_H
#include "game/gen/actor_proj_prpg_e.h"

extern const char *classname_actor_proj_homing_fragment;

class actor_proj_homing_fragment_e : public actor_proj_prpg_e {	// size 0xc0c
public:
	snd_element_t *engine_sound;	// 0xc08, name ours
	actor_proj_homing_fragment_e();
	virtual ~actor_proj_homing_fragment_e();
	virtual const char *get_classname() { return classname_actor_proj_homing_fragment; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	void steer_velocity(vec3_t &velocity, const vec3_t &direction, float rate, float dt);	// 0x42cc0: turns velocity
	void wrap_yaw_pitch(vec3_t &ypr);	// 0x491c0: wraps pitch and yaw into -180..180
};

#endif
