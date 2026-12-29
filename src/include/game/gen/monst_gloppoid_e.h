// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_GLOPPOID_E_H
#define GAME_MONST_GLOPPOID_E_H
#include "game/gen/monst_flying_e.h"
#include "game/gen/particles_e.h"

extern const char *classname_monst_gloppoid1;
extern const char *classname_monst_gloppoid2;

class monst_gloppoid_e : public monst_flying_e {	// size 0xf14
public:
	float pass_dist;	// 0xef0, how far from the player, on the side of the gloppoid, a pass ends
	float charge;	// 0xef4, from being hit with glopp; decays
	float last_dist;	// 0xef8, squared, to the destination
	float next_pass_time;	// 0xefc
	bool pass_blocked;	// 0xf00
	bool passing;	// 0xf01
	bool visiting;	// 0xf02, on the way to a player it has noticed
	bool visited;	// 0xf03
	bool charged;	// 0xf04
	snd_element_t *ambient_sound;	// 0xf08
	snd_element_t *attack_sound;	// 0xf0c
	particles_e *drool;	// 0xf10
	static monst_anim_set_t anims;	// 0x17f640
	monst_gloppoid_e();
	virtual ~monst_gloppoid_e();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual const char *get_damage_effect_script(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void handle_ai_request(double time, unsigned char type);
	virtual void update_combat_fallback();
	virtual void update_attack_ai();
	virtual void handle_player_behind();
	virtual void update_passive_ai();
	virtual bool is_player_below();
	virtual bool is_point_in_front(const vec3_t &point);
	virtual void handle_obstacle_ahead();
	virtual void select_stand_anim();
	virtual void launch_ranged_attack();
	virtual void handle_death(bool gib, bool in_front, int chance, int type);
	virtual void on_anim_start(int anim);
	virtual void on_anim_end(int anim);
	virtual const char *get_anim_set_name() { return "gloppoid_anims"; }
	virtual void finish_restore();
	virtual monst_anim_set_t *get_anim_set() { return &anims; }
	void start_attack_pass();	// 0x1fe90
	void update_drool();	// 0x20130
	void apply_charge_skins();	// 0x20630
	void restore_normal_skins();	// 0x206b0
};

#endif
