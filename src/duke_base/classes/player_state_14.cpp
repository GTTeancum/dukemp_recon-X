// State 14 of the player: kick. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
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

void player_state_14_t::enter(actor_player_e *p, int previous)
{
	time = p->server->loc_time;
	target = 0;
	hit_checked = false;
	wall_checked = false;
	kick_voice_played = false;
	p->request_main_anim(1);
}

void player_state_14_t::leave(actor_player_e *p, int next)
{
}

void player_state_14_t::store(actor_player_e *p, void *file)
{
}

void player_state_14_t::restore(actor_player_e *p, void *file)
{
}

void player_state_14_t::think(actor_player_e *p)
{
	if (p->on_ground) {
		p->move_velocity.set(0.0f, 0.0f, 0.0f);
		p->wanted_move_velocity.set(0.0f, 0.0f, 0.0f);
	}
	if (p->push_velocity.length_squared() > 0.001f)
		p->move_along_ground(p->push_velocity * p->server->loc_tdelta);
	if (!p->is_kick_anim(p->additive_state) && (p->move_velocity.length_squared() < 0.001 || !p->on_ground)) {
		if (p->on_ground)
			p->request_additive_anim(3);
		else
			p->request_additive_anim(4);
		object_e *enemy = find_nearest_actor(p, p->mass.dimensions[2] * 3.0f, 0x20);
		if (enemy) {
			target = enemy->uid;
			if ((enemy->type_user & 0x20) && (enemy->type_user & 0x40)) {
				p->request_additive_anim(5);
				p->mass.c_rotation = enemy->get_world_pos() - p->get_world_pos();
				p->mass.c_rotation[1] = 0.0f;
				p->mass.c_rotation.normalize();
				cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
				p->set_transforms_dirty();
			}
		}
	}
	if (p->is_kick_anim(p->additive_state)) {
		float sound_time, hit_time, sweep_time;
		float now = skmod_get_time();
		float t = now - (float)skmod_get_anim_parm(p->model_inst, p->additive_anims[0], 0);
		if (p->additive_state == 5) {
			sound_time = 0.5f;
			hit_time = 0.7f;
			sweep_time = 0.5f;
		} else if (p->additive_state == 3) {
			sound_time = 0.24000001f;
			hit_time = 0.344f;
			sweep_time = 0.24000001f;
		} else if (p->additive_state == 4) {
			sound_time = 0.05f;
			hit_time = 0.17f;
			sweep_time = 0.085f;
		}
		if (!kick_voice_played && t > sound_time) {
			p->play_event_sound(10, 0);
			kick_voice_played = true;
		}
		if (!hit_checked && t > hit_time) {
			resolve_kick_contact(p, false);
			hit_checked = true;
		}
		if (p->additive_state == 3 && !hit_checked && !wall_checked && t > sweep_time) {
			resolve_kick_contact(p, true);
			wall_checked = true;
		}
		if (get_anim_time_left(p->model_inst, p->additive_anims) <= 0.0f)
			p->set_state(3);
		if (p->additive_state == 4 && p->on_ground)
			p->set_state(3);
	}
	object_e *edge = 0;
	vec3_t pos;
	if (p->state_id != 8) {
		if (find_grabbable_edge(p, &pos, &edge)) {
			p->edge_object = edge;
			p->set_state(8);
			p->move_along_ground(pos - p->get_world_pos());
		}
	}
}

void player_state_14_t::physics(actor_player_e *p)
{
	if (p->get_player_cvar(22) <= 0.0f)
		p->apply_gravity();
}

void player_state_14_t::update_controls(actor_player_e *p)
{
}

void player_state_14_t::touch(actor_player_e *p, colldesc_t *desc)
{
}

// The hit of the kick; `wall': pushes the player back from a wall.

void player_state_14_t::resolve_kick_contact(actor_player_e *p, bool wall)
{
	tmatcher_t matcher, ignore;
	vec3_t size = p->mass.dimensions;
	bool hit = false;
	entity_t *enemy = 0;
	vec3_t from = p->get_world_pos();
	vec3_t to, point;
	p->mass.axial.matrix.mult_vector(&to, vec3_t(0.0f, 0.0f, 1.0f));
	to *= p->mass.dimensions[2] * 3.0f;
	to += from;
	if (p->additive_state == 4)
		to[1] -= p->mass.dimensions[2];
	if (target && !wall) {
		spawn_search("s=%d?u=%d?t=%d", p->sid, target, 2);
		entity_t *e = spawn_search_get();
		if (e) {
			if (!(e->type_user & 0x20) || !((monst_base_e *)e)->morph || !((monst_base_e *)e)->morph->active) {
				((actor_base_e *)e)->take_damage(1, get_kick_damage(), to - from, p, p);
				enemy = e;
				hit = true;
				point = ((object_e *)e)->get_world_pos();
			}
		}
		spawn_search_stop();
	} else {
		ignore.reset_rules(false);
		matcher.reset_rules(false);
		matcher.accept_superset(0x100, 0, true);
		matcher.deny_superset(0x100, 0x10000, false);
		matcher.deny_superset(0x100, 0x20000, false);
		matcher.deny_superset(2, 0x80, false);
		matcher.accept_superset(2, 0x20, true);
		matcher.accept_superset(2, 0x4000000, true);
		matcher.accept_superset(2, 0x10000000, true);
		if (p->additive_state != 4)
			size[1] -= 25.0f;
		else
			size[1] -= 15.0f;
		colldesc_t *desc = phys_bound_test(p->server, from, to, size, &matcher, &ignore);
		if (desc) {
			if (wall) {
				if ((desc->entity->type & 0x100) && !(desc->entity->type_user & 0x2000)) {
					float length = to.dist(from);
					float distance = desc->local_pos.dist(from);
					vec3_t dir;
					ypr_2_cartes(&dir, p->mass.c_rotation);
					dir.negate();
					p->apply_push(dir, (int)(1.0f - distance / length) * 400);
					p->request_additive_anim(0);
					p->set_state(3);
				}
			} else {
				vdatalist_t *history = phys_collide_history(p->server);
				if (history) {
					for (vdatalist_t::node_t *node = history->get_first(); node; node = history->get_next(node)) {
						colldesc_t *d = (colldesc_t *)vdatalist_t::get_data(node);
						if (d && d->entity && d->entity->uid != target) {
							entity_t *e = d->entity;
							if (e->type & 2) {
								if (!((e->type_user & 0x20) && ((monst_base_e *)e)->health <= 0.0f)) {
									float damage = get_kick_damage();
									if (p->kick_hits[2].target_uid == e->uid && p->kick_hits[1].target_uid == e->uid && (float)p->server->loc_time - p->kick_hits[1].hit_time < 1.5f) {
										damage *= 5.0f;
										p->show_popup_text("@@p_combo@@", 0xffcc99, -1.0f);
										memset(p->kick_hits, 0, sizeof(p->kick_hits));
									}
									if (p->additive_state == 4)
										damage *= 2.0f;
									((actor_base_e *)e)->take_damage(1, damage, to - from, p, p);
									p->record_kick_hit(e->uid, p->server->loc_time, 1);
									enemy = e;
									hit = true;
								}
							} else {
								((object_e *)e)->damage(p, get_kick_damage());
								hit = true;
							}
							point.set(0.0f, 0.0f, 70.0f);
							p->mass.axial.matrix.mult_point(&point);
						}
					}
				}
			}
		}
	}
	if (hit) {
		if (game_module->get_state()->has_mighty_boot > 0.0f) {
			actor_debris_e *debris = (actor_debris_e *)game_module->spawn_unsaved_entity(p->server, classname_actor_debris, 0);
			if (debris) {
				if (!strcmp("actor_debris", debris->get_classname())) {
					debris->set_debris_type("sparks");
					debris->set_debris_value("amount_min", 3.0f);
					debris->set_debris_value("amount_max", 5.0f);
					debris->set_debris_value("scale_min", 0.5f);
					debris->set_debris_value("scale_max", 0.5f);
					debris->set_debris_value("flare_deg", 30.0f);
					debris->mass.r_position.set(0.0f, 0.0f, 70.0f);
					p->mass.axial.matrix.mult_point(&debris->mass.r_position);
					debris->collision_override = 3;
				}
				debris->init();
			}
		}
		punch_flash_e *flash = (punch_flash_e *)game_module->spawn_unsaved_entity(p->server, classname_punch_flash, 0);
		if (flash) {
			flash->mass.r_position = point;
			flash->init();
		}
		if (enemy)
			game_module->spawn_damage_effect(enemy, point, from - to);
	}
	target = 0;
}
