// monst_roach: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_ROACH_E_H
#define GAME_MONST_ROACH_E_H
#include "game/gen/monst_shrunk_e.h"

extern const char *classname_monst_roach;

class monst_roach_e : public monst_shrunk_e {	// size 0xf04
public:
	snd_element_t *walk_sound1;	// 0xef0
	snd_element_t *walk_sound2;	// 0xef4
	snd_element_t *walk_sound3;	// 0xef8
	int walk_sound_index;	// 0xefc
	float next_walk_sound_time;	// 0xf00
	static monst_anim_set_t anims;	// 0x17f8e4
	monst_roach_e();
	virtual ~monst_roach_e();
	virtual const char *get_classname() { return classname_monst_roach; }
	virtual const char *get_default_name() { return classname_monst_roach; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual const char *get_damage_effect_script(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void init_collision_rules();
	virtual void handle_death(bool gib, bool in_front, int chance, int type);
	virtual const char *get_anim_set_name() { return "roach_anims"; }
	virtual monst_anim_set_t *get_anim_set() { return &anims; }
};

#endif
