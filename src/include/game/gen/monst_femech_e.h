// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_FEMECH_E_H
#define GAME_MONST_FEMECH_E_H
#include "game/gen/monst_ground_e.h"
#include "game/particle_system.h"
#include "game/game_types.h"
#include "game/electric_finger.h"

extern const char *classname_actor_debris;
extern const char *classname_actor_explo;

class monst_femech_e : public monst_ground_e {	// size 0x1d40
public:
	snd_element_t *attack_sound;	// 0xee0
	snd_element_t *step_sounds[2];	// 0xee4
	float step_time;	// 0xeec
	int step_count;	// 0xef0
	float explosion_part;	// 0xef4, the rest scales the number of debris parts
	float notice_time;	// 0xef8, seconds left
	bool noticed;	// 0xefc
	int run_chance;	// 0xf00, of 128
	float taunt_end_time;	// 0xf04
	int melee_damage_type;	// 0xf08
	electric_finger_t bolts[3];	// 0xf0c, between the joints of the whip
	c_item_t *flash_shader;	// 0x19c8
	vec3_t flash_vertices[6];	// 0x19cc
	vec2_t flash_uv[6];	// 0x1a14
	unsigned long flash_colors[6];	// 0x1a44
	bool flash;	// 0x1a5c
	vec3_t flash_position;	// 0x1a60
	float flash_alpha;	// 0x1a6c
	float flash_rate;	// 0x1a70
	float flash_time;	// 0x1a74
	particle_system_t sparks;	// 0x1a78
	static monst_anim_set_t anims;	// 0x17f5f4
	monst_femech_e();
	virtual ~monst_femech_e();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual const char *get_damage_effect_script(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void update_ai_state();
	virtual void update_combat_fallback();
	virtual void update_attack_ai();
	virtual void update_state_animation();
	virtual void launch_ranged_attack();
	virtual void strike_melee();
	virtual void explode_on_gib();
	virtual void receive_alert(const monst_alert_t *alert);
	virtual void handle_death(bool gib, bool in_front, int chance, int type);
	virtual void gib_body(bool gib);
	virtual bool try_stand_up();
	virtual bool try_crouch();
	virtual void on_anim_start(int anim);
	virtual const char *get_anim_set_name() { return "femech_anims"; }
	virtual void finish_restore();
	virtual monst_anim_set_t *get_anim_set() { return &anims; }
	virtual void handle_monster_event(int event, const monst_event_t *data);
	bool is_player_outside_melee_range();	// 0x199a0
	void update_footsteps();	// 0x1a390
	void start_muzzle_flash();	// 0x1a420
	void draw_muzzle_flash();	// 0x1a500
	void update_muzzle_flash();	// 0x1a650
	void emit_muzzle_sparks(const vec3_t &position);	// 0x1a6d0
	void update_whip_bolts();	// 0x1a890
};

#endif
