// actor_weap_gray: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_WEAP_GRAY_E_H
#define GAME_ACTOR_WEAP_GRAY_E_H
#include "game/gen/actor_weap_muzzle_light_e.h"

class actor_proj_gray_e;
class free_light_e;

extern const char *classname_actor_weap_gray;

class actor_weap_gray_e : public actor_weap_muzzle_light_e {	// size 0xcc0
public:
	float proj_damage;	// 0xbf4
	int last_variant;	// 0xbf8: of the attack animation, or -1
	actor_proj_gray_e *beam;	// 0xbfc: child
	float ammo_time;	// 0xc00: of the beam that is not paid yet
	float ammo_rate;	// 0xc04: "proj_ammo_rate"
	char unk_c08[24];
	matrix_t bone_matrix;	// 0xc20: of "weapon2"
	vec3_t beam_back;	// 0xc60
	vec3_t beam_start;	// 0xc6c
	snd_element_t *attack_sound;	// 0xc78
	int attack_anim;	// 0xc7c: variants of the animations
	int up_attack_anim;	// 0xc80
	int ladder_left_attack_anim;	// 0xc84
	int ladder_left_idle_anim;	// 0xc88
	int ladder_attack_anim;	// 0xc8c
	int ladder_idle_anim;	// 0xc90
	int ladder_back_attack_anim;	// 0xc94
	int ladder_back_idle_anim;	// 0xc98
	int swing_attack_anim;	// 0xc9c
	int crouch_attack_anim;	// 0xca0
	int idle_kind;	// 0xca4: 0, 1, 2 or -1
	free_light_e *beam_light;	// 0xca8: child "gray_light"
	bool allow_muzzle_drips;	// 0xcac
	snd_element_t *start_sound;	// 0xcb0
	snd_element_t *end_sound;	// 0xcb4
	bool end_pending;	// 0xcb8: the end sound was not played yet
	bool attack_update_pending;	// 0xcb9: c_handler ran since the last frame
	float next_shake;	// 0xcbc
	actor_weap_gray_e();
	virtual ~actor_weap_gray_e();
	virtual const char *get_classname() { return classname_actor_weap_gray; }
	virtual const char *get_default_name() { return classname_actor_weap_gray; }
	virtual void c_handler();
	void update_unholster();	// 0x56160: a copy in every weapon
	void update_holster();	// 0x550a0: a copy in every weapon
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void transform_weapon_point(vec3_t *out, const vec3_t &offset);
	virtual void read_weapon_property(const char *key, def_obj_t *def);
	void update_ladder_idle();	// 0x55fb0
	void update_beam_release();	// 0x56080
	void update_attack();	// 0x561e0
	void update_beam_aim();	// 0x56710
	void get_drip_launch(vec3_t *pos, vec3_t *dir);	// 0x56910
	void update_muzzle_drips();	// 0x56cd0
};

#endif
