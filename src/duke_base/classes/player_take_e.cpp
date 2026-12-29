// Names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/gen/player_take_e.h"
#include "game/gen/actor_player_e.h"
#include "game/player_stats.h"
#include "game/give_types.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_player_take = "player_take";

static const char *enum_take[] = { "Weapons & Ammo", (const char *)GIVE_WEAPON, "Keys", (const char *)GIVE_KEY, "Jetpack", (const char *)GIVE_JETPACK, 0 };
static int def_take = 3;

evalue_def_t player_take_e::evd_take = { &object_e::evd_useable, "take", 0, &def_take, ET_ENUM, 0x0, sizeof(int), -1, offsetof(player_take_e, take), -1, -1, 0, ME_INT, (void *)enum_take };

player_take_e::player_take_e()
{
	type |= 0x200000;
	take = def_take;
	trigger.assign(PA_input);
	trigger.set_type(PT_logical);
	regp(&trigger, "trigger");
	triggered.assign(PA_output);
	triggered.set_type(PT_logical);
	regp(&triggered, "triggered");
}

player_take_e::~player_take_e()
{
}

void player_take_e::c_handler()
{
	actor_player_e *player = game_module->get_local_player(0);
	entity_t::c_handler();
	if (trigger.changed) {
		trigger.reset();
		if (trigger.value && player) {
			switch (take) {
			case 9:
				player->live_stats->power[0] = 0;
				break;
			case 7:
				player->live_stats->keys[0] = 0;
				player->live_stats->keys[1] = 0;
				player->live_stats->keys[2] = 0;
				break;
			case 3:
				player->live_stats->have_weapon[1] = false;
				player->live_stats->have_weapon[2] = false;
				player->live_stats->have_weapon[3] = false;
				player->live_stats->have_weapon[4] = false;
				player->live_stats->have_weapon[5] = false;
				player->live_stats->have_weapon[6] = false;
				player->live_stats->ammo[0] = 0;
				player->live_stats->ammo[1] = 0;
				player->live_stats->ammo[2] = 0;
				player->request_weapon(0);
				break;
			}
		}
		triggered.send(sid, uid, 1);
	}
}
