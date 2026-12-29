// actor_explo: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_EXPLO_E_H
#define GAME_ACTOR_EXPLO_E_H
#include "game/gen/actor_mover_e.h"
#include "game/puddle.h"

class flashlight_e;


extern const char *classname_actor_explo;
extern const char *classname_actor_proj_explo;
extern const char *classname_explo_effect1;
extern const char *classname_sprite_explosion;

class actor_explo_e : public actor_mover_e {	// size 0xc54
public:
	bool update_enabled;	// 0xb1c
	bool keep_after_explosion;	// 0xb1d
	bool start_active;	// 0xb1e
	pin_t activate;	// 0xb20
	pin_t output;	// 0xb88
	puddle_setup_t puddle;	// 0xbf0
	flashlight_e *light;	// 0xc00, the flash of the explosion
	float flash_countdown;	// 0xc04, time the light has left in its phase
	float flash_fade_duration;	// 0xc08, length of the phase
	int flash_phase;	// 0xc0c, phase of the light: 0 off, 1 waiting, 2 fading
	vec3_t light_pos;	// 0xc10
	vec3_t field_c1c;	// 0xc1c
	float damage_amount;	// 0xc28
	float damage_radius;	// 0xc2c
	float effect_scale;	// 0xc30
	int explosion_count;	// 0xc34
	bool pending_removal;	// 0xc38
	int explosion_type;	// 0xc3c
	int explosion_kind;	// 0xc40
	float update_time;	// 0xc44
	float update_interval;	// 0xc48
	float explosion_delay;	// 0xc4c
	float removal_time;	// 0xc50
	actor_explo_e();
	virtual ~actor_explo_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_damage_radius; }
	virtual const char *get_classname() { return classname_actor_explo; }
	virtual const char *get_default_name() { return classname_actor_explo; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void set_explosion_delay(float delay);	// slot 131
	virtual void set_explosion_type(const char *type_name);	// slot 132
	virtual void set_explosion_kind(int kind);	// slot 133
	void update_flash();	// 0x66b20
	void detonate();	// 0x66d20
	void spawn_blast();	// 0x66d90
	void spawn_ground_dust();	// 0x66e50
	void spawn_glopp_explosion();	// 0x67090
	void spawn_sprite_explosion();	// 0x671b0
	void spawn_explosion_effect();	// 0x675e0
	static evalue_def_t evd_start_active, evd_explosion_type, evd_explosion_delay, evd_damage_amount, evd_damage_radius;
	static evalue_def_t *last_evalue_def() { return &evd_damage_radius; }
};

#endif
