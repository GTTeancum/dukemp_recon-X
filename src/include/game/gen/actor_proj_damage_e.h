// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
// Base of everything that is shot or explodes; all names are ours.
#ifndef GAME_ACTOR_PROJ_DAMAGE_E_H
#define GAME_ACTOR_PROJ_DAMAGE_E_H

#include "game/gen/actor_mover_e.h"
#include "game/game_types.h"

class actor_weapon_e;

class actor_proj_damage_e : public actor_mover_e {	// size 0xbd0
public:
	float spawn_time;	// 0xb1c
	float expire_time;	// 0xb20
	float now;	// 0xb24, server time of this frame
	float frame_time;	// 0xb28
	actor_weapon_e *weapon;	// 0xb2c, keeps a list of its projectiles
	actor_base_e *shooter;	// 0xb30, keeps a list of its projectiles
	touch_ignore_t ignored[5];	// 0xb34
	char unk_b84[60];
	float damage;	// 0xbc0
	float damage_radius;	// 0xbc4
	float field_bc8;	// 0xbc8
	float hits_remaining;	// 0xbcc
	actor_proj_damage_e();
	virtual ~actor_proj_damage_e();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void apply_acceleration(const vec3_t &acceleration);
	virtual void set_projectile_property(const char *key, float value) {}	// slot 131, sets a property by its name
	virtual void trigger_detonation() {}	// slot 132
	virtual void set_launch_weapon(actor_weapon_e *new_weapon);	// slot 133
	virtual void launch_with_velocity(const vec3_t &velocity);	// slot 134
	virtual void apply_blast_damage(float radius, float amount, entity_t *skip);	// slot 135, damages everything around
	bool is_expired() const { return now >= expire_time; }	// existence and name inferred: 0x3c050
	void update_ignored_contacts();	// 0x38f70
	void apply_ignored_contacts(tmatcher_t *matcher);	// 0x38fc0
	void ignore_contact(entity_t *entity, float time, bool keep, bool forever);	// 0x39000
	bool can_blast_reach(vec3_t from, vec3_t to, float offset, tmatcher_t *matcher);	// 0x39430
	bool measure_world_blast_distance(world_e *map, vec3_t pos, float radius_limit, float *nearest, vec3_t *center);	// 0x39670
	bool is_contact_ignored(entity_t *entity);	// 0x39860
	actor_base_e *get_damage_attacker();	// 0x398a0
	void get_contact_normal(colldesc_t *desc, vec3_t *normal);	// 0x398b0
	entity_base_t *find_shooter_shield();	// 0x39920
	void set_shooter(actor_base_e *new_shooter);	// 0x39980
};

#endif
