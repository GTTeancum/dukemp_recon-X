// monst_gatoroid3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_GATOROID3_E_H
#define GAME_MONST_GATOROID3_E_H
#include "game/gen/monst_gatoroid_e.h"

extern const char *classname_actor_debris;
extern const char *classname_monst_gatoroid3;

class monst_gatoroid3_e : public monst_gatoroid_e {	// size 0x1000
public:
	virtual const char *get_classname() { return classname_monst_gatoroid3; }
	virtual const char *get_default_name() { return classname_monst_gatoroid3; }
	virtual void init();
	virtual void touch(colldesc_t *);
	virtual bool can_react_to_player_contact();
	virtual void select_stand_anim();
	virtual void update_attack_state();
	virtual bool can_change_anim(int new_anim);
};

#endif
