// State 0 of the player: no control. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"

void player_state_0_t::enter(actor_player_e *p, int previous)
{
	p->old_input_bits = 0;
	p->input_bits = 0;
}

void player_state_0_t::leave(actor_player_e *p, int next)
{
}

void player_state_0_t::think(actor_player_e *p)
{
	if (p->push_velocity.length_squared() > 0.001f)
		p->move_along_ground(p->push_velocity * p->server->loc_tdelta);
	update_controls(p);
}

void player_state_0_t::physics(actor_player_e *p)
{
	p->apply_gravity();
}

void player_state_0_t::update_controls(actor_player_e *p)
{
	if (p->held_weapon)
		p->held_weapon->command &= ~WPF_FIRE;
}
