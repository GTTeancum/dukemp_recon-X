// actor_weap_geagle: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_WEAP_GEAGLE_E_H
#define GAME_ACTOR_WEAP_GEAGLE_E_H
#include "game/gen/actor_weap_muzzle_light_e.h"

class actor_debris_e;

extern const char *classname_actor_weap_geagle;

class actor_weap_geagle_e : public actor_weap_muzzle_light_e {	// size 0xd58
public:
	bool fire_queued;	// 0xbf4
	float shot_delay;	// 0xbf8
	float auto_reload_time;	// 0xbfc: "auto_reload_timer"
	float auto_reload_left;	// 0xc00
	int shots;	// 0xc04: since the last reload
	snd_element_t *attack_sounds[3];	// 0xc08
	snd_element_t *dryfire;	// 0xc14
	snd_element_t *reload_sound;	// 0xc18
	bool shot_pending;	// 0xc1c
	bool shot_ready;	// 0xc1d: timer 0 ended
	bool released;	// 0xc1e: the trigger
	actor_debris_e *casings;	// 0xc20: child "casingdebris"
	actor_debris_e *smoke;	// 0xc24: child "smokedebris"
	float proj_damage;	// 0xc28
	float auto_fire_time;	// 0xc2c
	float reload_time;	// 0xc30
	float reload_time_multiplier;	// 0xc34
	bool reloading;	// 0xc38
	int clip_amount;	// 0xc3c
	vec3_t smoke_offset;	// 0xc40
	float smoke_dir_offset;	// 0xc4c
	vec3_t launch_offset;	// 0xc50
	float launch_dir_offset;	// 0xc5c
	vec3_t casing_offset;	// 0xc60
	float casing_dir_offset;	// 0xc6c
	weapon_flash_t flash;	// 0xc70
	int attack_anim;	// 0xd1c: variants of the animations
	int up_attack_anim;	// 0xd20
	int reload_anim;	// 0xd24
	int ladder_left_attack_anim;	// 0xd28
	int ladder_left_idle_anim;	// 0xd2c
	int ladder_left_reload_anim;	// 0xd30
	int ladder_attack_anim;	// 0xd34
	int ladder_idle_anim;	// 0xd38
	int ladder_reload_anim;	// 0xd3c
	int ladder_back_attack_anim;	// 0xd40
	int ladder_back_idle_anim;	// 0xd44
	int ladder_back_reload_anim;	// 0xd48
	int swing_attack_anim;	// 0xd4c
	int swing_reload_anim;	// 0xd50
	int idle_kind;	// 0xd54: 0, 1, 2 or -1
	actor_weap_geagle_e();
	virtual ~actor_weap_geagle_e();
	virtual const char *get_classname() { return classname_actor_weap_geagle; }
	virtual const char *get_default_name() { return classname_actor_weap_geagle; }
	virtual void c_handler();
	void update_unholster();	// 0x587f0: a copy in every weapon
	void update_holster();	// 0x550a0: a copy in every weapon
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void precache_weapon_assets();
	virtual void on_weapon_timer(int event);
	virtual void transform_weapon_point(vec3_t *out, const vec3_t &offset);
	virtual void read_weapon_property(const char *key, def_obj_t *def);
	void update_ladder_idle();	// 0x54fc0
	void update_attack();	// 0x55120
	void start_reload(bool slow);	// 0x553e0
	void fire_shot();	// 0x55500
};

#endif
