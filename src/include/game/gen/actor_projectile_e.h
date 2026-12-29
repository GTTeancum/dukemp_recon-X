// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_PROJECTILE_E_H
#define GAME_ACTOR_PROJECTILE_E_H

#include "game/gen/actor_proj_damage_e.h"

class monst_ratoid_e;

class actor_projectile_e : public actor_proj_damage_e {	// size 0xbd4
public:
	monst_ratoid_e *throwing_ratoid;	// 0xbd0, the monster that evades this projectile
	actor_projectile_e();
	virtual ~actor_projectile_e();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void touch(colldesc_t *);
	void link_thrower(monst_ratoid_e *ratoid);	// 0x39ba0
	void unlink_thrower(monst_ratoid_e *ratoid);	// 0x39bd0
	void sub_44420();
	bool get_container_contact(entity_t *entity, vec3_t *pos, vec4_t *normal, float *dist);	// 0x47680
};

#endif
