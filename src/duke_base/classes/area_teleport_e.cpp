// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/area_teleport_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_teleffect_e.h"
#include "game/api.h"
#include <stddef.h>
#include <string.h>

const char *classname_area_teleport = "area_teleport";

static const char *enum_effect_type[] = { "Normal", (const char *)0, "None", (const char *)1, 0 };
static const char *enum_fade_style[] = { "Normal", (const char *)0, "Slow", (const char *)1, "None", (const char *)2, 0 };
static const float fade_times[] = { 0.2f, 2.0f, 0.0f };
static int def_start_on = 1;
static int def_effect_type = 1;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static float def_delay = 0.0f;
static int def_fade_style = 0;

evalue_def_t area_teleport_e::evd_rotation = { area_active_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(area_teleport_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t area_teleport_e::evd_target = { &area_teleport_e::evd_rotation, "target", 0, "", ET_STRING, 0x0, 32, -1, offsetof(area_teleport_e, target), -1, -1, 0, ME_STRING, 0 };
evalue_def_t area_teleport_e::evd_start_on = { &area_teleport_e::evd_target, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(area_teleport_e, start_on), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_teleport_e::evd_effect_type = { &area_teleport_e::evd_start_on, "effect_type", 0, &def_effect_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_teleport_e, effect_type), -1, -1, 0, ME_INT, (void *)enum_effect_type };
evalue_def_t area_teleport_e::evd_fade_style = { &area_teleport_e::evd_effect_type, "fade_style", 0, &def_fade_style, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_teleport_e, fade_style), -1, -1, 0, ME_INT, (void *)enum_fade_style };
evalue_def_t area_teleport_e::evd_delay = { &area_teleport_e::evd_fade_style, "delay", 0, &def_delay, ET_REAL, 0x0, 4, -1, offsetof(area_teleport_e, delay), -1, -1, 0, ME_REAL, 0 };

area_teleport_e::area_teleport_e()
{
	type_user |= 0x80;
	teleport_on.assign(PA_input);
	teleport_on.set_type(PT_logical);
	regp(&teleport_on, "teleport_on");
	force_trigger.assign(PA_input);
	force_trigger.set_type(PT_logical);
	regp(&force_trigger, "force_trigger");
	on_depart.assign(PA_output);
	on_depart.set_type(PT_logical);
	regp(&on_depart, "on_depart");
	on_arrive.assign(PA_output);
	on_arrive.set_type(PT_logical);
	regp(&on_arrive, "on_arrive");
	users.init_mm(4, &mm);
	destination_area = 0;
	transported_actor = 0;
	strcpy(target, "");
	start_on = def_start_on != 0;
	fade_direction = 0;
	fade_wait = 0.0f;
	delay = def_delay;
	fade_start_time = 0.0f;
	fade_enabled = false;
	effect_type = def_effect_type;
	fade_style = def_fade_style;
	transport_stage = 0;
	load_player_dimensions();
	teleport_effect = 0;
}

area_teleport_e::~area_teleport_e()
{
	while (users.get_count())
		users.remove_first();
}

void area_teleport_e::init()
{
	area_waypoint_e::init();
	spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x20, 0x80, target);
	destination_area = (area_teleport_e *)spawn_search_get();
	spawn_search_stop();
	teleport_on.send(sid, uid, start_on);
	force_trigger.receive(sid, uid, 0);
	if (!destination_area)
		error("target not found: %s", target);
}

void area_teleport_e::destroy()
{
	entity_t::destroy();
}

void area_teleport_e::handle_actor(actor_player_e *player)
{
	int inside = overlaps_entity(player);
	int was_inside = users.find_ptr_try(player, 0) != 0;
	if (inside) {
		if (!was_inside)
			users.append(player);
	} else if (users.find_ptr_try(player, 0)) {
		users.remove_pos(users.find_ptr(player, 0));
	}
	if (area_active.value && inside) {
		if (!was_inside && effect_type == 1)
			start_teleport(player);
		else if (force_trigger.value && effect_type == 0 && (player->type_user & 0x100))
			player->request_teleport(this);
	}
}

void area_teleport_e::start_teleport(actor_player_e *player)
{
	if (!transported_actor && teleport_on.value && destination_area) {
		transport_stage = 1;
		fade_direction = 1;
		transported_actor = player;
		fade_wait = 0.0f;
		if (effect_type == 0) {
			if (!teleport_effect) {
				teleport_effect = (actor_teleffect_e *)game_module->spawn_unsaved_entity(server, classname_actor_teleffect, 0);
				teleport_effect->init();
			}
			teleport_effect->mass.r_position = transported_actor->mass.r_position;
			teleport_effect->mass.c_rotation = transported_actor->mass.c_rotation;
			teleport_effect->set_transforms_dirty();
			fade_enabled = false;
			if (transported_actor->type_user & 2)
				teleport_effect->start_effect(transported_actor->model_inst, 0);
		} else {
			if ((player->type & 2) && (player->type_user & 0x100))
				player->set_state(0);
			fade_enabled = true;
		}
		fade_start_time = server->loc_time;
	} else if (!teleport_on.value) {
		player->take_damage(0, 1000.0f, vec3_t(0.0f, 0.0f, 0.0f), this, this);
	}
}

void area_teleport_e::move_to_destination()
{
	if (transported_actor && destination_area) {
		destination_area->users.append(transported_actor);
		if ((transported_actor->type & 2) && (transported_actor->type_user & 0x10))
			transported_actor->teleport_to(destination_area->get_world_pos(), destination_area->mass.c_rotation);
		else
			transported_actor->mass.r_position = destination_area->mass.r_position;
		if ((transported_actor->type & 2) && (transported_actor->type_user & 0x100))
			set_checkpoint(transported_actor, destination_area, true);
		destination_area->on_arrive.send(sid, uid, 1);
		on_depart.send(sid, uid, 1);
	}
}

void area_teleport_e::c_handler()
{
	float value = server->loc_tdelta;
	area_waypoint_e::c_handler();
	if (transported_actor && transport_stage == 1 && fade_direction == -1 && fade_wait <= 0.0f) {
		move_to_destination();
		fade_start_time = server->loc_time;
		fade_wait = 0.01f;
		if (teleport_effect && (transported_actor->type_user & 2)) {
			teleport_effect->mass.r_position = transported_actor->mass.r_position;
			teleport_effect->mass.c_rotation = transported_actor->mass.c_rotation;
			teleport_effect->set_transforms_dirty();
			teleport_effect->start_effect(transported_actor->model_inst, 1);
		}
		transport_stage = 2;
	} else if (transported_actor && transport_stage == 2 && (!teleport_effect || teleport_effect->is_effect_finished())) {
		if ((transported_actor->type & 2) && (transported_actor->type_user & 0x100)) {
			transported_actor->set_state(3);
			transported_actor->request_main_anim(0);
		}
		transported_actor = 0;
		transport_stage = 0;
	}
	if (fade_enabled) {
		if (fade_times[fade_style] > 0.0f) {
			if (fade_wait <= 0.0f && fade_direction != 0) {
				if (fade_direction > 0) {
					value = ((float)server->loc_time - fade_start_time) / fade_times[fade_style];
					if (game_module->get_black_fade() >= 1.0f) {
						fade_wait = delay;
						fade_direction = -1;
					}
				} else {
					value = (fade_times[fade_style] - ((float)server->loc_time - fade_start_time)) / fade_times[fade_style];
					if (game_module->get_black_fade() <= 0.0f)
						fade_direction = 0;
				}
				game_module->set_black_fade(value, false, false);
			} else if (fade_wait > 0.0f) {
				fade_wait = V_MAX(0.0f, fade_wait - value);
				fade_start_time = server->loc_time;
			}
		} else {
			fade_wait = 0.0f;
			fade_direction = fade_direction > 0 ? -1 : 0;
		}
	} else if (teleport_effect && teleport_effect->is_effect_finished()) {
		fade_enabled = true;
		fade_start_time = server->loc_time;
	}
}

void area_teleport_e::store_user_state(void *file)
{
	int version = 1;
	int id = 0;
	area_waypoint_e::store_user_state(file);
	vfs_write(file, &version, 4);
	for (vptrlist_t::node_t *node = users.get_first(); node; node = node->next) {
		id = ((entity_t *)node->ptr)->uid;
		vfs_write(file, &id, 4);
	}
	id = -2;
	vfs_write(file, &id, 4);
}

void area_teleport_e::restore_user_state(void *file)
{
	int version;
	int id;
	area_waypoint_e::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &id, 4);
	while (id != -2) {
		spawn_search("s=%d?t=%d?u=%d", sid, 2, id);
		entity_t *entity = spawn_search_get();
		if (entity)
			users.append(entity);
		spawn_search_stop();
		vfs_read(file, &id, 4);
	}
}
