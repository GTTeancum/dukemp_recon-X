// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/key_hole_e.h"
#include "game/game_process.h"
#include <stdio.h>
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_key_hole = "key_hole";

static const char *enum_key_type[] = { "Key Blue", (const char *)0, "Key Yellow", (const char *)1, "Key Red", (const char *)2, 0 };
static int def_bombs_required = 1;
static int def_key_type = 0;

evalue_def_t key_hole_e::evd_key_type = { activated_item_e::last_evalue_def(), "key_type", 0, &def_key_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(key_hole_e, key_type), -1, -1, 0, ME_INT, (void *)enum_key_type };
evalue_def_t key_hole_e::evd_bombs_required = { &key_hole_e::evd_key_type, "bombs_required", 0, &def_bombs_required, ET_INT, 0x0, sizeof(int), -1, offsetof(key_hole_e, bombs_required), -1, -1, 0, ME_INT, 0 };

key_hole_e::key_hole_e()
{
	key_type = def_key_type;
	output.assign(PA_output);
	output.set_type(PT_logical);
	regp(&output, "output");
	bombs_required = def_bombs_required;
	key_error_sound = 0;
	key_switch_sound = 0;
}

key_hole_e::~key_hole_e()
{
}

void key_hole_e::init()
{
	activated_item_e::init();
	key_error_sound = snd_new("sounds/e01/other/key_error.ogg", 1, server);
	key_switch_sound = snd_new("sounds/e01/other/key_switch.ogg", 1, server);
}

void key_hole_e::destroy()
{
	activated_item_e::destroy();
	if (key_error_sound) {
		snd_delete(key_error_sound);
	}
	key_error_sound = 0;
	if (key_switch_sound) {
		snd_delete(key_switch_sound);
	}
	key_switch_sound = 0;
}

void key_hole_e::activate_item(entity_t *user)
{
	const char *key_name = "";
	bool unlocked = false;
	if (is_activated)
		return;
	if (!(user->type & 2) || !(user->type_user & 0x100))
		return;
	actor_player_e *player = (actor_player_e *)user;
	if (!player->live_stats->keys[key_type]) {
		char text[256];
		player->play_voice("find_key", 0.5f, false, false);
		switch (key_type) {
		case 0:
			key_name = "@@p_blue@@";
			break;
		case 1:
			key_name = "@@p_yellow@@";
			break;
		case 2:
			key_name = "@@p_red@@";
			break;
		}
		sprintf(text, "@@p_you_need_the@@ %s @@p_key@@!", key_name);
		game_module->game->set_help_message(text, 2.0f, false);
	} else if ((float)bombs_required > player->live_stats->bombs) {
		player->play_voice("find_bomb", 0.5f, false, false);
		game_module->game->set_help_message("@@p_need_diffuse@@", 2.0f, false);
	} else {
		unlocked = true;
	}
	if (unlocked) {
		if (key_switch_sound) {
			snd_position(key_switch_sound, get_world_pos());
			snd_play(key_switch_sound);
		}
		activated_item_e::activate_item(user);
		output.send(sid, uid, 0);
	} else if (key_error_sound) {
		snd_position(key_error_sound, get_world_pos());
		snd_play(key_error_sound);
	}
}
