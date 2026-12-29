// firework: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_FIREWORK_E_H
#define GAME_FIREWORK_E_H
#include "game/gen/actor_game_fielder_e.h"

extern const char *classname_actor_explo;
extern const char *classname_firework;

class firework_e : public actor_game_fielder_e {	// size 0xb7c
public:
	firework_e();
	virtual ~firework_e();
	virtual const char *get_classname() { return classname_firework; }
	virtual const char *get_default_name() { return classname_firework; }
	virtual void init();
	virtual void touch(colldesc_t *);
	virtual void take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	void burst();	// 0x68c80
};

#endif
