// Names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/monst_roach_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_decal.h"

const char *classname_monst_roach = "monst_roach";

monst_anim_set_t monst_roach_e::anims;

monst_roach_e::monst_roach_e()
{
	walk_sound1 = 0;
	walk_sound2 = 0;
	walk_sound3 = 0;
	flags.bit_14 = true;
	monst_type = 3;
}

monst_roach_e::~monst_roach_e()
{
}

void monst_roach_e::init()
{
	monst_shrunk_e::init();
	shadow_width = 0.25f;
	walk_sound1 = snd_new("sounds/e03/monst/roachwlk01.ogg", 1, server);
	walk_sound2 = snd_new("sounds/e03/monst/roachwlk02.ogg", 1, server);
	walk_sound3 = snd_new("sounds/e03/monst/roachwlk03.ogg", 1, server);
	walk_sound_index = 1;
	next_walk_sound_time = 0.0f;
}

void monst_roach_e::destroy()
{
	if (walk_sound1) {
		snd_delete(walk_sound1);
		walk_sound1 = 0;
	}
	if (walk_sound2) {
		snd_delete(walk_sound2);
		walk_sound2 = 0;
	}
	if (walk_sound3) {
		snd_delete(walk_sound3);
		walk_sound3 = 0;
	}
	monst_shrunk_e::destroy();
}

void monst_roach_e::init_collision_rules()
{
	monst_shrunk_e::init_collision_rules();
	mass.coll_matcher.deny_superset(2, 0x10000000, false);
	mass.stop_matcher.deny_superset(2, 0x10000000, false);
}

void monst_roach_e::c_handler()
{
	if (is_suspended) {
		actor_game_fielder_e::c_handler();
		return;
	}
	monst_base_e::c_handler();
	if (pending_signal == SIG_term)
		return;
	float time = server->loc_time;
	if (!flags.dead && anim >= 15 && anim <= 16) {
		if (time > next_walk_sound_time) {
			if (walk_sound_index == 1) {
				snd_position(walk_sound1, mass.r_position);
				snd_play(walk_sound1);
				next_walk_sound_time = time + 0.03f;
			} else if (walk_sound_index == 2) {
				snd_position(walk_sound2, mass.r_position);
				snd_play(walk_sound2);
				next_walk_sound_time = time + 0.03f;
			} else {
				snd_position(walk_sound3, mass.r_position);
				snd_play(walk_sound3);
				next_walk_sound_time = time + 0.225f;
			}
			walk_sound_index++;
			if (walk_sound_index > 3)
				walk_sound_index = 1;
		}
	}
}

void monst_roach_e::handle_death(bool gib, bool in_front, int chance, int type)
{
	monst_base_e::handle_death(gib, in_front, chance, type);
	if (flags.stomped) {
		tmatcher_t matcher;
		decal_params_t params;
		game_module->get_no_decal_materials(&params.no_decal_materials, &params.no_decal_count);
		matcher.reset_rules(false);
		matcher.deny_superset(0x100, 0x10000, false);
		matcher.deny_superset(0x100, 0x20000, false);
		matcher.accept_superset(0x100, 0, true);
		vec3_t to = get_world_pos() - vec3_t(0.0f, 50.0f, 0.0f);
		decal_place(server, get_world_pos(), to, &matcher, "scripts/monst/roach_squish.sc", &params, 0, -1.0f);
	}
	if (walk_sound1 && snd_playing(walk_sound1))
		snd_stop(walk_sound1);
	if (walk_sound2 && snd_playing(walk_sound2))
		snd_stop(walk_sound2);
	if (walk_sound3 && snd_playing(walk_sound3))
		snd_stop(walk_sound3);
}
