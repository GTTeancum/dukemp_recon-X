// actor_proj_mduke_torp: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_PROJ_MDUKE_TORP_E_H
#define GAME_ACTOR_PROJ_MDUKE_TORP_E_H
#include "game/gen/actor_projectile_e.h"

extern const char *classname_actor_proj_mduke_torp;

class actor_proj_mduke_torp_e : public actor_projectile_e {	// size 0xbdc
public:
	snd_element_t *engine_sound;	// 0xbd4
	c_item_t *torpedo_shader;	// 0xbd8
	actor_proj_mduke_torp_e();
	virtual ~actor_proj_mduke_torp_e();
	virtual const char *get_classname() { return classname_actor_proj_mduke_torp; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
};

#endif
