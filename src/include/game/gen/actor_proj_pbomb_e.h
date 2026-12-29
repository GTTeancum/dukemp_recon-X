// actor_proj_pbomb: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_PROJ_PBOMB_E_H
#define GAME_ACTOR_PROJ_PBOMB_E_H
#include "game/gen/actor_projectile_e.h"

extern const char *classname_actor_explo;
extern const char *classname_actor_proj_pbomb;

class actor_proj_pbomb_e : public actor_projectile_e {	// size 0xc44
public:
	vec3_t bounce_velocity;	// 0xbd4
	bool bounced;	// 0xbe0
	vec3_t angles;	// 0xbe4
	vec3_t spin;	// 0xbf0
	bool detonation_pending;	// 0xbfc
	vec3_t gravity_force;	// 0xc00
	bool apply_gravity_next_step;	// 0xc0c
	bool landed;	// 0xc0d
	vec3_t probe;	// 0xc10
	float rest_yaw;	// 0xc1c
	vec3_t rest_rotation;	// 0xc20
	float bounce_fast;	// 0xc2c
	float bounce_slow;	// 0xc30
	bool was_overlapping_player;	// 0xc34
	snd_element_t *bounce_sound;	// 0xc38
	actor_proj_pbomb_e *next_bomb_group;	// 0xc3c: next group of bombs
	int bomb_count;	// 0xc40
	actor_proj_pbomb_e();
	virtual ~actor_proj_pbomb_e();
	virtual const char *get_classname() { return classname_actor_proj_pbomb; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void trigger_detonation();
	virtual void launch_with_velocity(const vec3_t &velocity);
	virtual void insert_gravity_force();	// slot 136
	void detonate();	// 0x4b220
	void set_bounce_spin();	// 0x4b8c0
	bool find_plane(entity_t *entity, vec3_t *pos, vec4_t *plane, float *dist);	// 0x44670
};

#endif
