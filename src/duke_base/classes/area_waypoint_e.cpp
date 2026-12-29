// Names: see the header.
#include <stddef.h>
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/area_waypoint_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "game/game_process.h"

const char *classname_area_waypoint = "area_waypoint";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t area_waypoint_e::evd_rotation = { area_active_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(area_waypoint_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };

area_waypoint_e::area_waypoint_e()
{
	type_user |= 0x100;
	tripped.assign(PA_output);
	tripped.set_type(PT_logical);
	tripped.value = 0;
	regp(&tripped, "tripped");
	area_player_e::load_player_dimensions();
}

area_waypoint_e::~area_waypoint_e()
{
}

// The linker folded this copy with actor_debris_e::edit_draw (0x653e0).
int area_waypoint_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	int command_count = 0;
	int point_count = 0;
	points[point_count] = mass.c_rotation;
	ypr_2_cartes(&points[point_count], points[point_count]);
	points[point_count] *= mass.dimensions[2] * 2.0f;
	const vec3_t &position = mass.r_position;
	points[point_count] += position;
	points[point_count + 1] = mass.r_position;
	commands[command_count].type = DTE_LINE;
	commands[command_count].offset = point_count;
	commands[command_count].count = 2;
	commands[command_count].color = 0xff80ff80;
	point_count += 2;
	command_count++;
	game_module->append_bounds_outline(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xff80ff80);
	return command_count;
}

void area_waypoint_e::handle_actor(actor_player_e *player)
{
	if (!tripped.value && area_active.value && overlaps_entity(player)) {
		if (!(player->type_user & 0x100) || player->on_ground) {
			set_checkpoint(player, this, true);
			tripped.send(sid, uid, 1);
		}
	}
}

void area_waypoint_e::set_checkpoint(actor_player_e *player, area_waypoint_e *destination, bool save)
{
	if ((player->type & 2) && (player->type_user & 0x100) && !player->is_dead()) {
		player->set_checkpoint(destination->server->name, destination->name);
		if (save)
			game_module->game->save_map_state(0, 0);
	}
}
