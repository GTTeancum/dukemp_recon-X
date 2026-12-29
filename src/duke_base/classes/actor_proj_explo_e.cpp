// Names: see the header.
#include "game/state_dirs.h"
#include "game/gen/actor_proj_explo_e.h"
#include "game/gen/game_module_t.h"
#include <string.h>

actor_proj_explo_e::actor_proj_explo_e()
{
	damage_radius = 150.0f;
	damage = 40.0f;
}

actor_proj_explo_e::~actor_proj_explo_e()
{
}

void actor_proj_explo_e::init()
{
	actor_proj_damage_e::init();
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
}

void actor_proj_explo_e::c_handler()
{
	actor_proj_damage_e::c_handler();
	apply_blast_damage(damage_radius, damage, 0);
	if (!pending_signal && !replicated)
		srv_kill(server, this);
}

void actor_proj_explo_e::set_projectile_property(const char *key, float value)
{
	if (strcmp("radius", key) == 0)
		damage_radius = value;
	else if (strcmp("amount", key) == 0)
		damage = value;
}

void actor_proj_explo_e::destroy()
{
	actor_proj_damage_e::destroy();
}

const char *classname_actor_proj_explo = "actor_proj_explo";
