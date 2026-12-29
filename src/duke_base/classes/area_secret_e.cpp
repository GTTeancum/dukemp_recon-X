// Names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/area_secret_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "game/game_process.h"
#include "game/player_stats.h"
#include "game/give_types.h"
#include <string.h>

const char *classname_area_secret = "area_secret";

area_secret_e::area_secret_e()
{
	type_user |= 8;
	output.assign(PA_output);
	output.set_type(PT_logical);
	regp(&output, "output");
	secret_sound = 0;
}

area_secret_e::~area_secret_e()
{
}

void area_secret_e::handle_actor(actor_player_e *player)
{
	if (overlaps_entity(player))
		output.send(sid, uid, 1);
	else
		output.send(sid, uid, 0);
	help_area_e::handle_actor(player);
	if (area_active.value && overlaps_entity(player) && (player->type & 2) && (player->type_user & 0x100)) {
		area_active.send(sid, uid, 0);
		player->live_stats->secrets += 1.0f;
		player->send_give_event(GIVE_HEALTH, 0, 5, true, false);
		if (secret_sound && !game_module->game->paused)
			snd_play(secret_sound);
	}
}

void area_secret_e::init()
{
	help_area_e::init();
	strcpy(message, "@@g001@@");
	show_multiple = false;
	secret_sound = snd_new("sounds/e01/other/secret_area.ogg", 0, server);
}

void area_secret_e::destroy()
{
	help_area_e::destroy();
	if (secret_sound) {
		snd_delete(secret_sound);
	}
	secret_sound = 0;
}
