// Names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/actor_proj_qr_barrel_e.h"
#include "game/gen/actor_proj_pbomb_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_qr_barrel = "actor_proj_qr_barrel";

actor_proj_qr_barrel_e::actor_proj_qr_barrel_e()
{
}

void actor_proj_qr_barrel_e::init()
{
	actor_proj_pbomb_e::init();
	mass.coll_matcher.deny_superset(2, 0x4000, false);
	mass.stop_matcher.deny_superset(2, 0x4000, false);
	mass.dimensions[0] = 50.0f;
	mass.dimensions[1] = 50.0f;
	mass.dimensions[2] = 50.0f;
	held = false;
}

actor_proj_qr_barrel_e::~actor_proj_qr_barrel_e()
{
}

// The linker folded this copy with actor_proj_pbomb_e::destroy (0x4fe60).
void actor_proj_qr_barrel_e::destroy()
{
	actor_projectile_e::destroy();
	if (bounce_sound) {
		snd_delete(bounce_sound);
	}
	bounce_sound = 0;
}

void actor_proj_qr_barrel_e::c_handler()
{
	actor_projectile_e::c_handler();
	if (detonation_pending == true) {
		detonate();
	}
}

void actor_proj_qr_barrel_e::touch(colldesc_t *desc)
{
	if (!held) {
		actor_proj_pbomb_e::touch(desc);
		trigger_detonation();
	}
}

void actor_proj_qr_barrel_e::physics()
{
	if (!held) {
		actor_proj_pbomb_e::physics();
	}
}

void actor_proj_qr_barrel_e::draw(const vec3_t &camera)
{
	actor_proj_pbomb_e::draw(camera);
}
