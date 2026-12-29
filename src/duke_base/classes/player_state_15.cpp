// State 15 of the player: sliding kick. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_state.h"
#include "game/game_types.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/monst_base_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/punch_flash_e.h"
#include <string.h>

float get_kick_damage();	// 0x7dfe0

void player_state_15_t::enter(actor_player_e *p, int previous)
{
	time = p->server->loc_time;
	p->play_event_sound(0, 0);
}

void player_state_15_t::leave(actor_player_e *p, int next)
{
	p->wanted_move_velocity.set(0.0f, 0.0f, 0.0f);
	p->move_velocity.set(0.0f, 0.0f, 0.0f);
	end_time = p->server->loc_time;
}

void player_state_15_t::store(actor_player_e *p, void *file)
{
}

void player_state_15_t::restore(actor_player_e *p, void *file)
{
}

void player_state_15_t::think(actor_player_e *p)
{
	if (time - end_time < 0.25f) {
		p->set_state(3);
		return;
	}
	p->request_main_anim(19);
	p->set_height_scale(0.5f);
	if ((float)p->server->loc_time - time > (double)0.4f) {
		if (!has_room_to_stand(p, 0, 0)) {
			if (!has_room_ahead(p)) {
				p->mass.c_rotation.negate();
				p->move_velocity.negate();
				p->wanted_move_velocity.negate();
			}
		} else {
			p->wanted_move_velocity.set(0.0f, 0.0f, 0.0f);
		}
	} else if (!has_room_ahead(p)) {
		if (!has_room_to_stand(p, 0, 0)) {
			p->mass.c_rotation.negate();
			p->move_velocity.negate();
			p->wanted_move_velocity.negate();
		} else {
			p->move_velocity.set(0.0f, 0.0f, 0.0f);
			p->wanted_move_velocity.set(0.0f, 0.0f, 0.0f);
		}
	}
	if (p->move_velocity.length_squared() < 0.001f)
		p->set_state(3);
}

void player_state_15_t::physics(actor_player_e *p)
{
	if (p->get_player_cvar(22) <= 0.0f)
		p->apply_gravity();
}

void player_state_15_t::update_controls(actor_player_e *p)
{
}

void player_state_15_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (!desc->is_forward_contact)
		return;
	if (!(desc->entity->type & 2)) {
		((object_e *)desc->entity)->damage(p, get_kick_damage());
		return;
	}
	if (!(desc->entity->type_user & 0x40) && !p->mass.stop_matcher.validate(desc->entity))
		return;
	float scale;
	if (!(desc->entity->type_user & 0x40)) {
		p->wanted_move_velocity.set(0.0f, 0.0f, 0.0f);
		p->move_velocity.set(0.0f, 0.0f, 0.0f);
		scale = 0.5f;
	} else {
		scale = 1.0f;
	}
	if ((desc->entity->type_user & 0x20) && ((monst_base_e *)desc->entity)->health <= 0.0f)
		return;
	int uid = desc->entity->uid;
	float damage = get_kick_damage() * scale;
	if (p->kick_hits[2].target_uid == uid && p->kick_hits[1].target_uid == uid && (float)p->server->loc_time - p->kick_hits[1].hit_time < 1.5f) {
		damage *= 5.0f;
		p->show_popup_text("@@p_combo@@", 0xffcc99, -1.0f);
		memset(p->kick_hits, 0, sizeof(p->kick_hits));
	}
	((actor_base_e *)desc->entity)->take_damage(1, damage, ((object_e *)desc->entity)->get_world_pos() - p->get_world_pos(), p, p);
	p->record_kick_hit(uid, p->server->loc_time, 0);
	if (desc->entity->type_user & 0x20)
		((monst_base_e *)desc->entity)->start_knockback(((object_e *)desc->entity)->get_world_pos() - p->get_world_pos(), 250);
	if (game_module->state->has_mighty_boot > 0.0f) {
		actor_debris_e *debris = (actor_debris_e *)game_module->spawn_unsaved_entity(p->server, classname_actor_debris, 0);
		if (debris) {
			if (!strcmp("actor_debris", debris->get_classname())) {
				debris->set_debris_type("sparks");
				debris->set_debris_value("amount_min", 3.0f);
				debris->set_debris_value("amount_max", 5.0f);
				debris->set_debris_value("scale_min", 0.5f);
				debris->set_debris_value("scale_max", 0.5f);
				debris->set_debris_value("flare_deg", 30.0f);
				debris->mass.r_position.set(0.0f, -20.0f, 30.0f);
				p->mass.axial.matrix.mult_point(&debris->mass.r_position);
				debris->collision_override = 3;
			}
			debris->init();
		}
	}
	punch_flash_e *flash = (punch_flash_e *)game_module->spawn_unsaved_entity(p->server, classname_punch_flash, 0);
	if (flash) {
		flash->mass.r_position.set(0.0f, -20.0f, 30.0f);
		p->mass.axial.matrix.mult_point(&flash->mass.r_position);
		flash->init();
		vec3_t dir = p->mass.c_rotation;
		dir.negate();
		ypr_2_cartes(&dir, dir);
		game_module->spawn_damage_effect(desc->entity, flash->mass.r_position, dir);
	}
}
