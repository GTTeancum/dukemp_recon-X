// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/crate_e.h"
#include "game/gen/actor_exploder_e.h"
#include "game/gen/game_module_t.h"
#include <memory.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

const char *classname_crate = "crate";

static const char *enum_crate_type[] = { "Normal", (const char *)0, "Exploding", (const char *)1, "Glopp", (const char *)2, 0 };
static int def_crate_type = 0;

evalue_def_t crate_e::evd_crate_type = { actor_exploder_e::last_evalue_def(), "crate_type", 0, &def_crate_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(crate_e, container_type), -1, -1, 0, ME_INT, (void *)enum_crate_type };

crate_e::crate_e()
{
	container_type = def_crate_type;
	explosion_sound_kind = 2;
}

crate_e::~crate_e()
{
}

void crate_e::init()
{
	actor_exploder_e::init();
	load_exploder(get_classname(), container_type);
	contents_family = 1;
	set_transforms_dirty();
}

void crate_e::break_open()
{
	if (type == 1) {
		play_break_effects(-1);
		actor_exploder_e::break_open();
	} else {
		play_break_effects(0);
		actor_exploder_e::break_open();
	}
}

const char *crate_e::get_damage_effect_script(float *)
{
	return "scripts/particles/damage_wood.sc";
}

void crate_e::edit_init()
{
	entity_base_t::edit_init();
	load_exploder_bounds();
	contents_family = 1;
}

bool crate_e::edit_val_changed(const char *name, int index, const char *value, const char *old_value)
{
	int kind = atoi(value);
	bool result = entity_base_t::edit_val_changed(name, index, value, old_value);
	if (!strncmp(name, "crate_type", 10)) {
		if (kind == 0) {
			for (int i = contents_count - 1; i >= 0; i--) {
				if (contents[i] > 0) {
					if (i < contents_count - 1) {
						memcpy(&contents[i], &contents[i + 1], (contents_count - i - 1) * sizeof(int));
					}
					set_value_size("contents", contents_count - 1);
					result = true;
				}
			}
		} else if (kind == 1) {
			for (int i = contents_count - 1; i >= 0; i--) {
				if (contents[i] > 0) {
					if (i < contents_count - 1) {
						memcpy(&contents[i], &contents[i + 1], (contents_count - i - 1) * sizeof(int));
					}
					set_value_size("contents", contents_count - 1);
					result = true;
				}
			}
		} else {
			for (int i = contents_count - 1; i >= 0; i--) {
				if (contents[i] > 0) {
					if (i < contents_count - 1) {
						memcpy(&contents[i], &contents[i + 1], (contents_count - i - 1) * sizeof(int));
					}
					set_value_size("contents", contents_count - 1);
					result = true;
				}
			}
		}
	} else if (!strncmp(name, "contents", 13)) {
		return true;
	}
	return result;
}

int crate_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	int command_count = 0;
	int point_count = 0;
	game_module->append_bounds_outline(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xffee0000);
	return command_count;
}
