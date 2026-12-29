// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_WEAP_MUZZLE_LIGHT_E_H
#define GAME_ACTOR_WEAP_MUZZLE_LIGHT_E_H
#include "game/gen/actor_weapon_e.h"

class free_light_e;

class actor_weap_muzzle_light_e : public actor_weapon_e {	// size 0xbf4
public:
	free_light_e *light;	// 0xbcc: child "weaponlightflash"
	float light_time;	// 0xbd0
	int light_state;	// 0xbd4: 1 switch on, 2 switch off
	vec3_t light_position;	// 0xbd8
	vec3_t light_offset;	// 0xbe4: "muzzle_light_offset", from the hand
	float light_dir_offset;	// 0xbf0: "muzzle_light_dir_offset", in the direction of fire
	actor_weap_muzzle_light_e();
	virtual ~actor_weap_muzzle_light_e();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void update_muzzle_light();	// slot 145
};

#endif
