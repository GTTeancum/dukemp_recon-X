// Names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/actor_projectile_e.h"
#include "game/gen/monst_ratoid_e.h"
#include "game/game_material.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_collide.h"
#include "p3/if_material.h"

actor_projectile_e::actor_projectile_e()
{
}

actor_projectile_e::~actor_projectile_e()
{
}

void actor_projectile_e::init()
{
	throwing_ratoid = 0;
	actor_proj_damage_e::init();
}

void actor_projectile_e::link_thrower(monst_ratoid_e *ratoid)
{
	if (throwing_ratoid)
		unlink_thrower(throwing_ratoid);
	ratoid->refs++;
	refs++;
	throwing_ratoid = ratoid;
	ratoid->grenade = this;
}

void actor_projectile_e::unlink_thrower(monst_ratoid_e *ratoid)
{
	if (ratoid == throwing_ratoid) {
		throwing_ratoid->refs--;
		refs--;
		throwing_ratoid->avoid = false;
		throwing_ratoid->grenade = 0;
		throwing_ratoid = 0;
	}
}

void actor_projectile_e::destroy()
{
	if (throwing_ratoid)
		unlink_thrower(throwing_ratoid);
	actor_proj_damage_e::destroy();
}

void actor_projectile_e::c_handler()
{
	actor_proj_damage_e::c_handler();
	if (throwing_ratoid && !throwing_ratoid->avoid && !throwing_ratoid->avoided) {
		if (get_world_velocity().length_squared() < 25.0f)
			throwing_ratoid->avoid = true;
	}
}

void actor_projectile_e::touch(colldesc_t *desc)
{
	actor_proj_damage_e::touch(desc);
	if (get_world_velocity().length_squared() > 0.001f) {
		if (desc->entity && (desc->entity->type & 0x200000) && (desc->entity->type_user & 0x400)) {
			material_t *data = material_get_data(desc->material_idx);
			if (data) {
				game_material_t *material = (game_material_t *)data;
				if (material) {
					object_e *dust = (object_e *)game_module->spawn_unsaved_script(server, material->dust_script.get_text(), 0);
					if (dust) {
						dust->mass.r_position = get_world_pos();
						dust->mass.c_rotation = vec3_t(90.0f, 0.0f, 0.0f);
					}
				}
			}
		}
	}
}
