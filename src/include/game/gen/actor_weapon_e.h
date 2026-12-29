// Base of the weapons, an unregistered class; all names are ours.
#ifndef GAME_ACTOR_WEAPON_E_H
#define GAME_ACTOR_WEAPON_E_H
#include "game/gen/actor_model_e.h"
#include "game/anim_set.h"
#include "game/object_list.h"

class actor_proj_damage_e;

// Number of the state and of its animation; the values are the positions in weapon_state_names (weapon_states.h).
enum weapon_state_t {
	WPS_NONE, WPS_IDLE, WPS_UNHOLSTERING, WPS_HOLSTERING, WPS_SPINUP, WPS_SPINDOWN, WPS_ATTACKING, WPS_COUNT
};

// Bits of actor_weapon_e::command and actor_weapon_e::status
enum {
	WPF_DRAWN = 1, WPF_FIRE = 2
};

// Delayed call of on_weapon_timer
struct weapon_timer_t {	// size 0xc
	bool active;	// 0x0
	int id;	// 0x4
	float time;	// 0x8
};

// The animation fades out
struct weapon_fade_t {	// size 0x10
	bool active;	// 0x0
	float left;	// 0x4
	float time;	// 0x8
	bool keep_status;	// 0xc
};

// Flash at the muzzle: two triangles
struct weapon_flash_t {	// size 0xac
	c_item_t *shader;	// 0x0
	bool active;	// 0x4
	float end_time;	// 0x8
	vec3_t vertices[6];	// 0xc
	vec2_t texcoords[6];	// 0x54
	unsigned long colors[6];	// 0x84
	vec3_t position;	// 0x9c, relative to the weapon
	bool position_valid;	// 0xa8
};

// How the owner stands
struct weapon_pose_t {	// size 0x7
	bool up;	// 0x0: aims up
	bool crouched;	// 0x1
	bool running;	// 0x2
	bool ladder;	// 0x3
	bool ladder_left;	// 0x4
	bool ladder_back;	// 0x5
	bool swinging;	// 0x6
};

class actor_weapon_e : public actor_model_e {	// size 0xbcc
public:
	int weapon;	// 0xb00: index of the weapon
	int command;	// 0xb04: WPF_*, what the owner wants
	int status;	// 0xb08: WPF_*, what the weapon does
	int old_command;	// 0xb0c
	int state;	// 0xb10: weapon_state_t
	float now;	// 0xb14
	float last_shot;	// 0xb18
	float idle_delay;	// 0xb1c
	anim_desc_t *anim_desc;	// 0xb20
	skmod_control_t cur_anim;	// 0xb24: on the model of the owner
	bool anim_done;	// 0xb28
	float anim_end;	// 0xb2c
	anim_set_t *anims;	// 0xb30
	bool anim_stopped;	// 0xb34
	weapon_fade_t fade;	// 0xb38
	vec3_t field_b48;	// 0xb48
	object_list_t<actor_proj_damage_e> projectiles;	// 0xb54: they know this weapon
	const char *anim_class;	// 0xb80: "single", "heavy" or "throw"
	weapon_pose_t pose;	// 0xb84: how the owner stands
	bool was_crouched;	// 0xb8b
	bool weapon_anims_disabled;	// 0xb8c: no more animations
	weapon_timer_t timers[5];	// 0xb90
	actor_weapon_e();
	virtual ~actor_weapon_e();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void precache_weapon_assets() {}	// slot 128
	virtual void request_weapon_switch();	// slot 129
	virtual void disable_weapon_anims();	// slot 130
	virtual void on_weapon_timer(int event) {}	// slot 131
	virtual void get_aim_direction(vec3_t *dir);	// slot 132
	virtual void transform_weapon_point(vec3_t *out, const vec3_t &offset);	// slot 133
	virtual void transform_flash_point(vec3_t *out, const vec3_t &offset);	// slot 134
	virtual bool play_weapon_anim(int id, int variant = 0, float speed = 1.0f, float a4 = -1.0f, float a5 = -1.0f, float priority = -1.0f);	// slot 135
	virtual float get_anim_time_left();	// slot 136
	virtual void update_weapon_anim();	// slot 137
	virtual void pause_weapon_anim();	// slot 138
	virtual void fade_weapon_anim(float time, bool keep_status);	// slot 139
	virtual void read_weapon_property(const char *key, def_obj_t *def);	// slot 140
	virtual void draw_muzzle_flash(weapon_flash_t *flash);	// slot 141
	virtual c_item_t *get_anim_model();	// slot 142
	virtual int find_weapon_state(const char *name);	// slot 143
	virtual void load_weapon_anims(anim_set_t *set, const char *section);	// slot 144
	void get_shot_origin(vec3_t *pos);	// 0x508f0
	void start_weapon_timer(float delay, int id);	// 0x50f50: starts a timer
	int find_free_timer();	// 0x50fa0: free timer or -1
	void run_weapon_timers(float time);	// 0x50fc0: runs the timers
	void track_projectile(actor_proj_damage_e *projectile);	// 0x51000
	void untrack_projectile(actor_proj_damage_e *projectile);	// 0x51040
	bool has_projectile(actor_proj_damage_e *projectile);	// 0x51070
	void unlink_projectiles();	// 0x510b0: the projectiles forget this weapon
	actor_base_e *get_wielder();	// 0x510f0: owner, if it is an actor
	void load_weapon_properties(const char *section);	// 0x51110: reads the properties of the weapon
	void update_weapon_pose();	// 0x51520: state of the player that owns the weapon
	void get_wielder_velocity(vec3_t *velocity);	// 0x516b0
	void remove_weapon_anim();	// 0x51730
	void precache_weapon_item(const char *path);	// 0x51500
};

#endif
