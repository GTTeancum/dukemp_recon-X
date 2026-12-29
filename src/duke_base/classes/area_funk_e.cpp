// Names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_funk_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"

const char *classname_area_funk = "area_funk";

area_funk_e::area_funk_e()
{
}

area_funk_e::~area_funk_e()
{
}

void area_funk_e::handle_actor(actor_player_e *player)
{
	if (area_active.value && overlaps_entity(player) && (player->type & 2) && (player->type_user & 0x100)) {
		player->in_funk_area = true;
	}
}
