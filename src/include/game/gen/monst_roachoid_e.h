// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_ROACHOID_E_H
#define GAME_MONST_ROACHOID_E_H
#include "game/gen/monst_ground_e.h"

class actor_proj_glopp_e;

class monst_roachoid_e : public monst_ground_e {	// size 0xeec
public:
	snd_element_t *hiss_sound1;	// 0xee0
	snd_element_t *hiss_sound2;	// 0xee4
	snd_element_t *spit_sound;	// 0xee8
	monst_roachoid_e();
	virtual ~monst_roachoid_e();
	virtual const char *get_default_name() = 0;
	virtual void init();
	virtual void destroy();
	virtual const char *get_damage_effect_script(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void set_alpha(float alpha);
	virtual void init_collision_rules();
	virtual void update_attack_ai();
	virtual void launch_ranged_attack();
	virtual void handle_death(bool gib, bool in_front, int chance, int type);
	virtual const char *get_anim_set_name() { return "roachoid_anims"; }
	virtual monst_anim_set_t *get_anim_set() { return &anims; }
	actor_proj_glopp_e *spit_glopp();	// 0x28b70: spits
	static monst_anim_set_t anims;	// 0x17f6d0
};

#endif
