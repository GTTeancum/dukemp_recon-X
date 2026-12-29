// actor_proj_explo: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_PROJ_EXPLO_E_H
#define GAME_ACTOR_PROJ_EXPLO_E_H
#include "game/gen/actor_proj_damage_e.h"

class actor_proj_explo_e : public actor_proj_damage_e {	// size 0xbd0
public:
	actor_proj_explo_e();
	virtual ~actor_proj_explo_e();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void set_projectile_property(const char *key, float value);
};

#endif
