// Names: see the header.
#include "game/gen/area_player_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_defs.h"

area_player_e::area_player_e()
{
	type_user |= 2;
}

area_player_e::~area_player_e()
{
}

void area_player_e::handle_actor(actor_player_e *player)
{
}

void area_player_e::load_player_dimensions()
{
	if (game_module) {
		def_pool_t *defs = game_module->get_def_pool(DEF_PLAYER);
		if (defs) {
			def_obj_t *info = defs->find("player_info", -1);
			if (info) {
				mass.dimensions = info->get_point("dimensions", -1);
			}
		}
	}
}
