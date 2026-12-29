// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#pragma hdrstop
#include "game/gen/forcefield_e.h"
#include "game/give_types.h"

const char *classname_forcefield = "forcefield";

forcefield_e::forcefield_e()
{
	set_dimensions(vec3_t(32.0f, 32.0f, 32.0f));
	animated = 1;
	stays = 1;
}

forcefield_e::~forcefield_e()
{
}

void forcefield_e::init()
{
	powerup_e::init();
	set_part_skin_by_name("shieldbelt_center", "models/e01/powerups/shieldbelt_center.shd");
	set_part_skin_by_name("shieldbelt_spheres", "models/e01/powerups/shieldbelt_spheres.shd");
}

int forcefield_e::pick_up(actor_player_e *player)
{
	player->send_give_event(GIVE_FORCEFIELD, 0, 0, true, true);
	return powerup_e::pick_up(player);
}

void forcefield_e::c_handler()
{
	powerup_e::c_handler();
	if (pick_up_time > 0.0f && get_time() - pick_up_time > max_power[1]) {
		if (respawn_state == 0) {
			start_respawn();
		} else if (respawn_state == 2) {
			appear();
			pick_up_time = 0.0f;
		}
	}
}

void forcefield_e::set_desc(pickup_desc_t *desc)
{
	powerup_e::set_desc(desc);
	strcpy(desc->model, "models/e01/powerups/shieldbelt_pickup.grn");
	strcpy(desc->skin, "models/e01/powerups/shieldbelt_spheres.shd");
}
