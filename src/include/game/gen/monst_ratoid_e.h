// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_RATOID_E_H
#define GAME_MONST_RATOID_E_H
#include "game/gen/monst_ground_e.h"

class actor_projectile_e;

class monst_ratoid_e : public monst_ground_e {	// size 0xee8
public:
	actor_projectile_e *grenade;	// 0xee0, the grenade in flight
	bool avoid;	// 0xee4, the grenade comes back
	bool avoided;	// 0xee5
	bool fleeing;	// 0xee6
	bool fled;	// 0xee7
	static monst_anim_set_t anims;	// 0x17f6b0
	monst_ratoid_e();
	virtual ~monst_ratoid_e();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual void update_combat_fallback();
	virtual void update_attack_ai();
	virtual void handle_player_behind();
	virtual void launch_ranged_attack();
	virtual const char *get_anim_set_name() { return "ratoid_anims"; }
	virtual monst_anim_set_t *get_anim_set() { return &anims; }
	virtual entity_t *spawn_grenade() = 0;	// slot 214, spawns a grenade
	virtual void precache_grenades() = 0;	// slot 215
};

#endif
