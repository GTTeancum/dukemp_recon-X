// actor_weap_arifle: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_WEAP_ARIFLE_E_H
#define GAME_ACTOR_WEAP_ARIFLE_E_H
#include "game/gen/actor_weap_muzzle_light_e.h"

class actor_debris_e;

extern const char *classname_actor_weap_arifle;

class actor_weap_arifle_e : public actor_weap_muzzle_light_e {	// size 0xd78
public:
	float spin;	// 0xbf4: seconds of spinning
	bool spun_up;	// 0xbf8
	float spin_up_time;	// 0xbfc
	snd_element_t *attack_loop;	// 0xc00
	snd_element_t *attack_end;	// 0xc04
	int loop_state;	// 0xc08: of the sound; 1 start, 2 plays, 3 and 4 stop
	snd_element_t *dryfire;	// 0xc0c
	snd_element_t *spin_up_sound;	// 0xc10
	snd_element_t *spin_down_sound;	// 0xc14
	bool spinning;	// 0xc18
	float next_dryfire;	// 0xc1c
	float loop_stop_time;	// 0xc20
	int rounds;	// 0xc24: to be shot in this frame
	int rounds_per_sec;	// 0xc28
	int burst;	// 0xc2c: rounds that follow when the trigger is released
	actor_debris_e *casings;	// 0xc30: child "casingdebris"
	actor_debris_e *smoke;	// 0xc34: child "smokedebris"
	weapon_flash_t flash;	// 0xc38
	float proj_damage;	// 0xce4
	float shot_time;	// 0xce8
	vec3_t smoke_offset;	// 0xcec
	float smoke_dir_offset;	// 0xcf8
	vec3_t launch_offset;	// 0xcfc
	float launch_dir_offset;	// 0xd08
	vec3_t casing_offset;	// 0xd0c
	float casing_dir_offset;	// 0xd18
	float cone_ang_start;	// 0xd1c
	float cone_ang_end;	// 0xd20
	float cone_ang_time;	// 0xd24
	float cone_time;	// 0xd28: left
	int attack_anim;	// 0xd2c: variants of the animations
	int up_attack_anim;	// 0xd30: attack, pose.up
	int ladder_left_attack_anim;	// 0xd34: attack, pose.ladder and pose.ladder_left
	int ladder_left_idle_anim;	// 0xd38: idle, pose.ladder and pose.ladder_left
	int ladder_attack_anim;	// 0xd3c: attack, pose.ladder
	int ladder_idle_anim;	// 0xd40: idle, pose.ladder
	int ladder_back_attack_anim;	// 0xd44: attack, pose.ladder and pose.ladder_back
	int ladder_back_idle_anim;	// 0xd48: idle, pose.ladder and pose.ladder_back
	int swing_attack_anim;	// 0xd4c: attack, pose.swinging
	int crouch_attack_anim;	// 0xd50: attack, pose.crouched
	char unk_d54[4];
	int field_d58;	// 0xd58
	int field_d5c;	// 0xd5c
	int idle_kind;	// 0xd60: 0, 1, 2 or -1
	double flare_end;	// 0xd68
	c_item_t *flare;	// 0xd70
	int attack_variant()
	{
		int variant = attack_anim;
		if (pose.ladder == true) {
			if (pose.ladder_back == true)
				variant = ladder_back_attack_anim;
			else if (pose.ladder_left == true)
				variant = ladder_left_attack_anim;
			else
				variant = ladder_attack_anim;
		} else if (pose.swinging == true) {
			variant = swing_attack_anim;
		} else if (pose.up == true) {
			variant = up_attack_anim;
		} else if (pose.crouched == true) {
			variant = crouch_attack_anim;
		}
		return variant;
	}
	actor_weap_arifle_e();
	virtual ~actor_weap_arifle_e();
	virtual const char *get_classname() { return classname_actor_weap_arifle; }
	virtual const char *get_default_name() { return classname_actor_weap_arifle; }
	virtual void c_handler();
	void update_unholster();	// 0x56160: a copy in every weapon
	void update_holster();	// 0x550a0: a copy in every weapon
	virtual void init();
	virtual void post_init();
	virtual void pre_destroy();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void precache_weapon_assets();
	virtual void transform_weapon_point(vec3_t *out, const vec3_t &offset);
	virtual void read_weapon_property(const char *key, def_obj_t *def);
	virtual void transform_weapon_bone_point(vec3_t *out, const vec3_t &offset);	// slot 146
	void update_ladder_idle();	// 0x52370
	void update_spinup();	// 0x52440
	void update_spindown();	// 0x52740
	void queue_rounds();	// 0x52800
	void fire_rounds(int count);	// 0x52bf0
	void draw_muzzle_flare();	// 0x53300
	void update_attack_loop();	// 0x53570
};

#endif
