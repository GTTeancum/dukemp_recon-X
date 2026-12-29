

// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/monst_shrunk_e.h"
#include "game/gen/monst_base_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <stdlib.h>
#include "game/gen/actor_gibs_e.h"
#include "game/ai_server.h"
#include "p3/p3_defs.h"

static int def_morph_target_level = 1;

evalue_def_t monst_shrunk_e::evd_morph_target_level = { monst_base_e::last_evalue_def(), "morph_target_level", 0, &def_morph_target_level, ET_INT, 0x0, sizeof(int), -1, offsetof(monst_shrunk_e, morph_target_level), -1, -1, 0, ME_INT, 0 };

monst_shrunk_e::monst_shrunk_e()
{
	type_user |= 64;
	flags.shrunk = true;
	flags.can_morph = true;
	sound_time = 0.0f;
	sound = 0;
	sound_name = 0;
	field_bdc = 2;
	morph_target_level = def_morph_target_level;
}

monst_shrunk_e::~monst_shrunk_e()
{
}

void monst_shrunk_e::init()
{
	monst_base_e::init();
	morph->target_level = morph_target_level;
}

void monst_shrunk_e::init_collision_rules()
{
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_ptr(this);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 128, false);
	mass.stop_matcher.deny_superset(2, 32, false);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.accept_superset(2, 64, true);
	mass.coll_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 128, false);
	mass.coll_matcher.deny_superset(2, 0x100, false);
}

void monst_shrunk_e::destroy()
{
	monst_base_e::destroy();
	if (sound) {
		snd_delete(sound);
		sound = 0;
	}
}

void monst_shrunk_e::update_ai_state()
{
	if (state < 20) {
		if (flags.alert) {
			set_alert_time(0.0f, false);
		}
		if (!on_ground) {
			state = 9;
		} else {
			update_passive_ai();
			if (anim != 14 && anim != 13 && state != 13 && state != 12) {
				handle_obstacle_ahead();
				handle_drop_ahead();
			} else {
				next_state_time = server->loc_time;
			}
		}
	}
}

vec3_t monst_shrunk_e::choose_patrol_point(int index)
{
	object_e *target = game_module->get_ai_server(server)->nearest_target(this);
	if (target && target->get_world_pos().dist_squared(mass.r_position) < 1000.0f * 1000.0f)
		return target->get_world_pos();
	return monst_ground_e::choose_patrol_point(index);
}

void monst_shrunk_e::play_periodic_sound(const char *name, int min, int max)
{
	if (get_time() > sound_time) {
		if (!sound || !snd_playing(sound)) {
			if (!sound_name || name != sound_name) {
				if (sound)
					snd_delete(sound);
				sound = snd_new(name, 1, server);
				sound_name = name;
			}
			if (sound) {
				snd_position(sound, get_world_pos());
				snd_play(sound);
			}
			sound_time = (float)get_time() + rand() % (max - min) + min;
		}
	}
}

void monst_shrunk_e::gib_body(bool gib)
{
	if (!flags.gibbed && death_type != 3) {
		if (!gib && health > -30.0f)
			return;
		if (atoi(cvar_get("g_gore")->get_value())) {
			actor_gibs_e *gibs = (actor_gibs_e *)game_module->spawn_unsaved_entity(server, classname_actor_gibs, 0);
			if (gibs) {
				gibs->set_gib_type("chunks");
				gibs->spread = true;
				gibs->space = mass.dimensions;
				if (monst_type == 2) {
					gibs->force_multiplier = 1.0f;
					gibs->amount_min = 12;
					gibs->amount_max = 13;
					gibs->size_min = 0.5f;
					gibs->size_max = 1.0f;
					gibs->flare_degree = 180.0f;
				} else if (monst_type == 0) {
					gibs->force_multiplier = 0.8f;
					gibs->amount_min = 5;
					gibs->amount_max = 7;
					gibs->size_min = 0.4f;
					gibs->size_max = 0.8f;
					gibs->flare_degree = 160.0f;
				} else {
					if (monst_type == 3)
						gibs->puss = true;
					gibs->force_multiplier = 0.6f;
					gibs->amount_min = 2;
					gibs->amount_max = 3;
					gibs->size_min = 0.2f;
					gibs->size_max = 0.4f;
					gibs->flare_degree = 140.0f;
				}
				gibs->mass.r_position = mass.r_position;
				gibs->puss = flags.bit_14;
				gibs->init();
			}
			flags.gibbed = true;
			draw_enabled = false;
			corpse_remove_frames = 1;
		}
		mass.physics = 0;
	}
}
