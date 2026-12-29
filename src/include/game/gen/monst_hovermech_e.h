// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_HOVERMECH_E_H
#define GAME_MONST_HOVERMECH_E_H
#include "game/gen/monst_flying_e.h"
#include "game/gen/free_light_e.h"
#include "game/gen/lens_flare_e.h"
#include "game/gen/particles_e.h"

extern const char *classname_actor_debris;
extern const char *classname_actor_explo;

class monst_hovermech_e : public monst_flying_e {	// size 0xf54
public:
	char unk_ef0[4];
	snd_element_t *click_sound;	// 0xef4
	snd_element_t *idle_sound;	// 0xef8
	snd_element_t *attack_sound;	// 0xefc
	float next_click_time;	// 0xf00
	float idle_rate;	// 0xf04
	float height_factor;	// 0xf08
	free_light_e *flash_light;	// 0xf0c
	float flash_time;	// 0xf10
	float flash_duration;	// 0xf14
	int flash_state;	// 0xf18, 1: due, 2: fading, 3 to 5: waiting
	vec3_t flash_position;	// 0xf1c
	vec3_t field_f28;	// 0xf28
	float frame_time;	// 0xf34
	float click_delay;	// 0xf38
	int field_f3c;	// 0xf3c
	particles_e *trail;	// 0xf40
	int eye_part;	// 0xf44
	lens_flare_e *flare;	// 0xf48
	short eye_state;	// 0xf4c
	bool has_flare;	// 0xf4e
	bool field_f4f;	// 0xf4f
	bool avoiding;	// 0xf50
	bool noticed;	// 0xf51
	static monst_anim_set_t anims;	// 0x17f664
	monst_hovermech_e();
	virtual ~monst_hovermech_e();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual const char *get_damage_effect_script(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void handle_net_message(unsigned char message);
	virtual void handle_ai_request(double time, unsigned char type);
	virtual void think();
	virtual void update_ai_state();
	virtual void update_alert_ai();
	virtual void update_combat_fallback();
	virtual void update_attack_ai();
	virtual void update_passive_ai();
	virtual void handle_death(bool gib, bool in_front, int chance, int type);
	virtual const char *get_anim_set_name() { return "hovermech_anims"; }
	virtual void finish_restore();
	virtual monst_anim_set_t *get_anim_set() { return &anims; }
	void steer_around_obstacles();	// 0x223c0
	void spawn_explosion_debris(bool on);	// 0x226d0
	void start_camera_scan();	// 0x22850
	void update_camera_flash();	// 0x228e0
	void update_trail();	// 0x22b80
	void eject_casing(const vec3_t &position, const vec3_t &rotation);	// 0x22c70
};

#endif
