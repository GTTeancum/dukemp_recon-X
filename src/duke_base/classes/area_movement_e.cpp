// Names: see the header.
#include "game/gen/area_movement_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"

area_movement_e::area_movement_e()
{
	type_user |= 4;
}

area_movement_e::~area_movement_e()
{
}

void area_movement_e::handle_actor(actor_player_e *player)
{
}
