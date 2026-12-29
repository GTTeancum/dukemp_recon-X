// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_SECURITYMECH_E_H
#define GAME_MONST_SECURITYMECH_E_H
#include "game/gen/monst_ground_e.h"

extern const char *classname_actor_debris;
extern const char *classname_actor_explo;

struct mech_event_t {	// size 0xc
	bool active;	// 0x0
	int type;	// 0x4, 0: step, 1: last step, 2: charge, 3: fall
	float time;	// 0x8
};

class monst_securitymech_e : public monst_ground_e {	// size 0xf60
public:
	snd_element_t *attack_sound;	// 0xee0
	snd_element_t *walk_sound1;	// 0xee4
	snd_element_t *walk_sound2;	// 0xee8
	snd_element_t *walk_sound1b;	// 0xeec
	snd_element_t *walk_sound2b;	// 0xef0
	snd_element_t *fall_sound;	// 0xef4
	float walk_step2;	// 0xef8, times of the steps in the animations
	float run_step2;	// 0xefc
	float turn_step2;	// 0xf00
	float walk_step1;	// 0xf04
	float run_step1;	// 0xf08
	float turn_step1;	// 0xf0c
	bool left_foot;	// 0xf10
	bool charging;	// 0xf11
	int field_f14;	// 0xf14
	bool alert_shown;	// 0xf18
	mech_event_t events[5];	// 0xf1c
	float advance_time;	// 0xf58
	int advance_state;	// 0xf5c, 1: waits, 2: advances
	monst_securitymech_e();
	virtual ~monst_securitymech_e();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void take_damage_from_hit(int type, float damage, const damage_source_t *source);
	virtual const char *get_damage_effect_script(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void on_bullet_hit(entity_t *entity);
	virtual void update_attack_ai();
	virtual void launch_ranged_attack();
	virtual void explode_on_gib();
	virtual void handle_death(bool gib, bool in_front, int chance, int type);
	virtual void on_anim_start(int anim);
	virtual void on_anim_end(int anim);
	virtual const char *get_anim_set_name() { return "securitymech_anims"; }
	virtual monst_anim_set_t *get_anim_set() { return &anims; }
	void schedule_anim_event(float delay, int type);	// 0x2ab60: adds an event
	int find_free_anim_event();	// 0x2abb0: a free event
	void dispatch_due_anim_events(float now);	// 0x2abd0: runs the events that are due
	void clear_anim_events(bool keep_step);	// 0x2ac10: clears the events
	void run_anim_event(int type);	// 0x2ac80: runs an event
	void play_and_schedule_steps();	// 0x2add0: a step
	static monst_anim_set_t anims;	// 0x17f6f4
};

#endif
