// Names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/area_hide_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "game/player_states.h"
#include <stddef.h>

const char *classname_area_hide = "area_hide";

static const int def_hide_type = 0;
static const char *enum_hide_type[] = { "When crouched", (const char *)0, "When still", (const char *)1, "Always", (const char *)2, 0 };

evalue_def_t area_hide_e::evd_hide_type = { area_active_e::last_evalue_def(), "hide_type", 0, &def_hide_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_hide_e, hide_type), -1, -1, 0, ME_INT, (void *)enum_hide_type };

area_hide_e::area_hide_e()
{
	hide_type = 0;
}

area_hide_e::~area_hide_e()
{
}

void area_hide_e::handle_actor(actor_player_e *player)
{
	if (area_active.value && overlaps_entity(player) && (player->type & 2) && (player->type_user & 0x100)) {
		switch (hide_type) {
		case 0:
			if (player->main_anim_state == 4)
				player->can_be_seen = 0;
			break;
		case 1:
			if (!(player->input_bits & PI_LEFT) && !(player->input_bits & PI_RIGHT) && !(player->input_bits & PI_JUMP)
				&& !(player->input_bits & PI_FIRE) && !(player->input_bits & PI_KICK) && !(player->input_bits & PI_FIRE2))
				player->can_be_seen = 0;
			break;
		case 2:
			player->can_be_seen = 0;
			break;
		}
	}
}
