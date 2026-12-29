// monst_roachoid3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_ROACHOID3_E_H
#define GAME_MONST_ROACHOID3_E_H
#include "game/gen/monst_roachoid_e.h"

extern const char *classname_monst_roachoid3;

class monst_roachoid3_e : public monst_roachoid_e {	// size 0xef4
public:
	bool ducked;	// 0xeec
	float duck_time;	// 0xef0, -1: none
	virtual const char *get_classname() { return classname_monst_roachoid3; }
	virtual const char *get_default_name() { return classname_monst_roachoid3; }
	virtual void c_handler();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual void update_attack_ai();
	virtual void update_state_animation();
	virtual bool can_play_hurt_anim();
	virtual void on_anim_start(int anim);
	virtual void on_anim_end(int anim);
	virtual void finish_restore();
};

#endif
