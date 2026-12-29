// Names: see the header.
#include "game/weapon_states.h"
#include "game/gen/actor_weap_muzzle_light_e.h"
#include "game/gen/free_light_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_ci.h"

actor_weap_muzzle_light_e::actor_weap_muzzle_light_e()
{
	light = 0;
	light_time = 0.0f;
	light_state = 0;
}

actor_weap_muzzle_light_e::~actor_weap_muzzle_light_e()
{
}

void actor_weap_muzzle_light_e::destroy()
{
	actor_weapon_e::destroy();
}

void actor_weap_muzzle_light_e::init()
{
	actor_weapon_e::init();
	for (entity_base_t *child = child_list; child; child = child->next_in_context) {
		if (child->type & 0x40 && stricmp(child->name, "weaponlightflash") == 0 && strcmp("free_light", child->get_classname()) == 0) {
			light = (free_light_e *)child;
			light->activate.send(sid, uid, 0);
			light->start_on = false;
			break;
		}
	}
}

void actor_weap_muzzle_light_e::c_handler()
{
	actor_weapon_e::c_handler();
	update_muzzle_light();
}

void actor_weap_muzzle_light_e::update_muzzle_light()
{
	if (light) {
		switch (light_state) {
		case 1:
			if (now > light_time) {
				light_time = now + 0.05f;
				light_state = 2;
				light->activate.send(sid, uid, 1);
				light->mass.r_position = light_position;
				light->set_transforms_dirty();
			}
			break;
		case 2:
			if (now > light_time) {
				light_state = 0;
				light->activate.send(sid, uid, 0);
			}
			break;
		}
	}
}

void actor_weap_muzzle_light_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
}
