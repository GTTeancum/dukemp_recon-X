// Names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/monst_pig_e.h"
#include "game/gen/monst_shrunk_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_decal.h"

const char *classname_monst_pig = "monst_pig";

monst_anim_set_t monst_pig_e::anims;

void monst_pig_e::init()
{
	monst_shrunk_e::init();
}

void monst_pig_e::destroy()
{
	monst_shrunk_e::destroy();
}

monst_pig_e::monst_pig_e()
{
	monst_type = 0;
}

monst_pig_e::~monst_pig_e()
{
}

void monst_pig_e::c_handler()
{
	if (is_suspended) {
		actor_game_fielder_e::c_handler();
	} else {
		monst_base_e::c_handler();
		if (pending_signal != SIG_term && !flags.dead) {
			play_periodic_sound("sounds/e01/monst/pig.ogg", 5, 15);
		}
	}
}

void monst_pig_e::handle_death(bool gib, bool in_front, int chance, int type)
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
		decal_place(server, get_world_pos(), to, &matcher, "scripts/monst/rat_squish.sc", &params, 0, -1.0f);
	}
	if (sound && snd_playing(sound))
		snd_stop(sound);
}
