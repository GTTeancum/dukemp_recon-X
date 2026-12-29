// State 3 of the player: on the ground and in the air. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/activated_item_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/area_switch_e.h"
#include "game/gen/area_teleport_e.h"
#include "game/gen/monst_base_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/game_track_e.h"
#include "game/gen/monkey_bar_e.h"
#include <stdlib.h>
#include <math.h>

// Order of the voices in the talks: A, B, C.
static int talks[6][3] = {
	{ 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 }
};

void player_state_3_t::enter(actor_player_e *p, int previous)
{
	p->track_enabled = true;
	p->gravity_disabled = false;
	p->use_target = 0;
	p->target_ladder = 0;
	p->monkey_bar = 0;
	p->edge_object = 0;
	if (p->held_weapon)
		p->held_weapon->draw_enabled = true;
	idle_time = 0.0f;
	talk_line = -1;
	talk_order = 0;
	update_slope_anims(p);
}

void player_state_3_t::leave(actor_player_e *p, int next)
{
}

void player_state_3_t::think(actor_player_e *p)
{
	update_controls(p);
	update_jump_anim(p);
	update_slope_anims(p);
	if (p->main_anim_state == 7 && p->fall_origin[1] - p->get_world_pos()[1] > 300.0f && p->wanted_main_anim_state != 7 && p->wanted_main_anim_state != 6 && p->wanted_main_anim_state != 8)
		p->request_additive_anim(10);
	if (p->push_velocity.length_squared() > 0.001f)
		p->move_along_ground(p->push_velocity * p->server->loc_tdelta);
	p->jump_peak[1] = V_MAX(p->jump_peak[1], p->get_world_pos()[1]);
	if (p->wanted_main_anim_state == 3 && p->main_anim_state != 3 || p->wanted_main_anim_state == 1 && p->main_anim_state == 3)
		p->spawn_surface_dust(vec3_t(0.0f, -p->mass.dimensions[1], p->mass.dimensions[2] * -0.5f), vec3_t(0.0f, 0.0f, -1.0f), 0);
	if (p->get_height_scale() < 1.0f) {
		unsigned int type, type_user;
		if (!has_room_to_stand(p, &type, &type_user) && !(type & 0x1000000)) {
			float speed = p->get_player_cvar(0);
			p->request_main_anim(19);
			if (!has_room_ahead(p))
				p->mass.c_rotation.negate();
			vec3_t dir, back;
			ypr_2_cartes(&dir, p->mass.c_rotation);
			p->move_along_ground(dir * speed * p->server->loc_tdelta);
		}
	}
	check_interactions(p);
}

void player_state_3_t::physics(actor_player_e *p)
{
	if (p->get_player_cvar(22) <= 0.0f)
		p->apply_gravity();
}

static inline float flat_length(const vec2_t &v)
{
	return (float)sqrt(v[0] * v[0] + v[1] * v[1]);
}

static inline vec2_t flat(const float x, const float z)
{
	vec2_t v(x, z);
	return v;
}

void player_state_3_t::update_controls(actor_player_e *p)
{
	vec3_t move(0.0f, 0.0f, 0.0f), view, gravity;
	float scale = 1.0f;
	int anim = 1;
	bool busy = p->additive_state == 10 || p->additive_state == 15 || p->additive_state == 16;
	float dt = p->server->loc_tdelta;
	float now = p->server->loc_time;
	unsigned int input = p->input_bits;
	unsigned int old_input = p->old_input_bits;
	if (input == 0 && !(fabs(p->ground_pitch) > 0.001f))
		idle_time += dt;
	else
		idle_time = 0.0f;
	if (p->main_anim_state != 2 && ((input & PI_LEFT) && !(old_input & PI_LEFT) || (input & PI_RIGHT) && !(old_input & PI_RIGHT)))
		p->step_start_time = now;
	if (!busy) {
		move = get_side_move_dir(p, false, &view);
		if (!(old_input & PI_KICK) && (input & PI_KICK) && p->main_anim_state != 4) {
			if (p->main_anim_state == 3 && p->move_velocity.length_squared() > 100.0f)
				p->set_state(15);
			else
				p->set_state(14);
		}
	}
	update_idle_anim(p);
	p->wanted_move_velocity.set(0.0f, 0.0f, 0.0f);
	if (!busy && move.length_squared() > 0.0001 && p->current_track && (!(input & PI_DOWN) || p->get_player_cvar(22) > 0.0f)) {
		if (has_step_clearance(p)) {
			if (p->on_ground && !(now - p->step_start_time >= 0.11f))
				anim = 2;
			else if (p->in_funk_area && p->on_ground) {
				p->move_velocity.set(0.0f, 0.0f, 0.0f);
				p->step_start_time = now;
			} else {
				p->wanted_move_velocity = move * p->get_player_cvar(0);
				anim = 3;
			}
		}
	}
	if ((p->main_anim_state == 2 || anim == 2) && anim != 3) {
		anim = 2;
		move = get_side_move_dir(p, true, &view);
		p->wanted_move_velocity = move * p->get_player_cvar(0);
	}
	if (move.length_squared() > 0.001 && p->main_anim_state != 2) {
		p->mass.c_rotation = move;
		p->mass.c_rotation.normalize();
		cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
	}
	if ((input & PI_DOWN) && !(input & PI_UP)) {
		if (p->get_player_cvar(22) > 0.0f) {
			p->set_delta(vec3_t(0.0f, dt * -300.0f, 0.0f));
		}
		if (p->on_ground)
			scale = 0.5f;
	}
	p->set_height_scale(scale);
	if (!busy && p->get_height_scale() < 1.0f) {
		p->wanted_move_velocity.set(0.0f, 0.0f, 0.0f);
		anim = 4;
		p->clear_movement(false);
	}
	if ((input & PI_UP) && !(input & PI_DOWN)) {
		if (p->get_player_cvar(22) > 0.0f) {
			p->set_delta(vec3_t(0.0f, dt * 300.0f, 0.0f));
		}
		if (!busy)
			p->request_additive_anim(2);
	}
	if (p->held_weapon) {
		p->held_weapon->command &= ~WPF_FIRE;
		bool fire = (input & PI_FIRE) != 0;
		if (p->held_weapon->weapon == 1)
			fire |= (input & PI_FIRE2) != 0;
		if (!busy && !p->pending_weapon && fire && !p->is_kick_anim(p->additive_state))
			p->held_weapon->command |= WPF_FIRE;
	}
	if (!busy && (input & PI_JUMP) && !(old_input & PI_JUMP)) {
		if (p->on_ground) {
			if (try_jump(p))
				anim = 5;
		} else {
			if ((float)p->server->loc_time - p->jump_start_time > 0.2f && p->boost_block_time < p->jump_start_time && p->jump_origin[1] - 50.0f <= p->mass.r_position[1]) {
				if (flat_length(flat(p->get_world_velocity()[0], p->get_world_velocity()[2])) >= p->get_player_cvar(0) * 0.75f)
					anim = 8;
				p->apply_acceleration(vec3_t(0.0f, -p->mass.position_velocity[1], 0.0f));
				if (!(fabs(p->mass.position_velocity[1]) <= p->get_player_cvar(5)) && (!(p->old_physics_velocity[1] > 0.0f) || !(p->mass.position_velocity[1] < 0.0f))) {
					p->apply_acceleration(vec3_t(0.0f, p->get_player_cvar(2), 0.0f));
				} else {
					game_module->get_gravity_force(p, &gravity);
					gravity /= p->mass.weight;
					float height = p->get_player_cvar(2) * p->get_player_cvar(2) / (gravity[1] * 2.0f);
					height = fabs(p->get_player_cvar(1) * p->get_player_cvar(1) / (gravity[1] * 2.0f) + height) - (p->mass.r_position[1] - p->jump_origin[1]);
					p->apply_acceleration(vec3_t(0.0f, sqrt(fabs(height * gravity[1] * 2.0f)), 0.0f));
				}
				p->play_event_sound(1, 0);
			}
			p->boost_block_time = p->server->loc_time;
		}
	}
	if (get_anim_time_left(p->model_inst, p->additive_anims) > 0.0f) {
		if (p->additive_state == 10)
			p->request_additive_anim(10);
		if (p->additive_state == 15)
			p->request_additive_anim(15);
		if (p->additive_state == 16)
			p->request_additive_anim(16);
	}
	if (p->push_anim_request > 0) {
		if (p->push_anim_request == 2)
			p->request_additive_anim(16);
		else
			p->request_additive_anim(15);
		p->push_anim_request = 0;
	}
	p->request_main_anim(anim);
}

void player_state_3_t::update_jump_anim(actor_player_e *p)
{
	bool keep = false;
	vec3_t end;
	if ((p->main_anim_state == 5 || p->main_anim_state == 8) && get_anim_time_left(p->model_inst, p->main_anims) > 0.0f) {
		keep = true;
		p->request_main_anim(p->main_anim_state);
	}
	if (p->wanted_main_anim_state == 5 || p->wanted_main_anim_state == 8)
		keep = true;
	if (p->main_anim_state >= 5 && p->main_anim_state <= 7) {
		vec2_t side(p->get_world_velocity()[0], p->get_world_velocity()[2]);
		float speed = (float)sqrt(side[0] * side[0] + side[1] * side[1]);
		speed /= p->get_player_cvar(0);
		speed = V_MAX(0.0f, V_MIN(1.0f, speed));
		for (int i = 0; p->main_anims[i]; i++) {
			float age = (float)skmod_get_time() - (float)skmod_get_anim_parm(p->model_inst, p->main_anims[i], 0);
			float t = V_MAX(0.0f, V_MIN(1.0f, age * 3.3333333f));
			if (*p->main_anim_tags[i] == 'm') {
				float weight = t * speed;
				if (skmod_get_anim_parm(p->model_inst, p->main_anims[i], 4) != weight)
					skmod_set_anim_parm(p->model_inst, p->main_anims[i], 4, weight);
			} else if (*p->main_anim_tags[i] == 'i') {
				float weight = (1.0f - speed) * t;
				if (skmod_get_anim_parm(p->model_inst, p->main_anims[i], 4) != weight)
					skmod_set_anim_parm(p->model_inst, p->main_anims[i], 4, weight);
			}
		}
	}
	if (!keep && !p->on_ground) {
		vec3_t to = p->mass.r_position - vec3_t(0.0f, 10.0f, 0.0f);
		if (!phys_bound_collide(p->server, p->mass.r_position, to, p->mass.dimensions, &end, &p->mass.stop_matcher, &p->mass.stop_matcher)) {
			p->request_main_anim(6);
			if (p->get_player_cvar(1) * -0.5f > p->mass.position_velocity[1]) {
				p->request_main_anim(7);
				if (p->main_anim_state != 7)
					p->fall_origin = p->get_world_pos();
			}
		}
	}
}

// Sends the server what the player asks for: switches, teleports, ladders, tracks, bars, items and edges.

// Whether the player can use this object: a hint is shown.

static inline void net_send_vector(entity_t *e, const vec3_t &v, bool reliable)
{
	e->net_send(&v, sizeof(v), reliable);
}

void player_state_3_t::check_interactions(actor_player_e *p)
{
	bool found = false;
	unsigned int input = p->input_bits;
	unsigned int old_input = p->old_input_bits;
	object_e *edge = 0;
	bool level = false;
	bool loop = false;
	float now = p->server->loc_time;
	vec3_t point, delta;
	spawn_search("s=%d?g=%d", p->sid, 0xe1);
	entity_t *e = spawn_search_get();
	while (e && !found) {
		if (can_show_use_hint(p, e))
			p->show_hint_arrow(e);
		if ((e->type & 0x20) && ((area_active_e *)e)->area_active.value && ((area_active_e *)e)->overlaps_entity(p)) {
			if ((e->type_user & 0x20) && ((area_switch_e *)e)->can_press()) {
				if (!(input & PI_LOOK) && (input & PI_UP) && !(old_input & PI_UP)) {
					if (p->server->flags & 8) {
						p->net_send_u8(7, true);
						p->net_send_u32(e->uid, true);
					}
					found = true;
				}
			} else if ((e->type_user & 0x80) && !((area_teleport_e *)e)->effect_type) {
				if (p->on_ground && !(input & PI_LOOK) && (input & PI_UP) && !(old_input & PI_UP)) {
					p->request_teleport((area_teleport_e *)e);
					found = true;
				}
			} else if (e->type_user & 0x40) {
				if (((area_ladder_e *)e)->can_grab_ladder(p, &level)) {
					vec3_t target = ((area_ladder_e *)e)->get_world_pos();
					target[1] = 0.0f;
					if (!level && p->current_track)
						p->current_track->project_point_to_track(&target);
					vec3_t rotation;
					rotation = p->mass.c_rotation;
					vec3_t origin(p->mass.r_position[0], 0.0f, p->mass.r_position[2]);
					delta = target - origin;
					if (delta.length_squared() > 0.001) {
						delta.normalize();
						cartes_2_ypr(&rotation, delta);
					}
					if (p->server->flags & 8) {
						p->net_send_u8(10, true);
						net_send_vector(p, target, true);
						net_send_vector(p, rotation, true);
						net_send_vector(p, p->mass.c_rotation, true);
						p->net_send_u32(e->uid, true);
					}
					found = true;
				}
			} else if (e->type_user & 1) {
				game_track_e *track = (game_track_e *)e;
				if (track->get_track_type() == 2) {
					float y, height;
					if (track->can_enter_track(p, &y, &height, &loop) || loop) {
						vec3_t pos, target, rotation;
						bool start = false;
						int segment, step;
						pos = p->mass.r_position;
						if (y <= height) {
							segment = 0;
							step = 0;
							target = track->route_point[track->route_point_count - 1];
						} else {
							segment = track->route_point_count - 2;
							step = track->step_count[segment] - 1;
							target = track->route_point[0];
						}
						pos[1] = 0.0f;
						track->project_point_to_track(&pos);
						vec3_t origin(p->mass.r_position[0], 0.0f, p->mass.r_position[2]);
						delta = pos - origin;
						if (delta.length_squared() < 0.001)
							delta = target - origin;
						delta.normalize();
						cartes_2_ypr(&rotation, delta);
						if (!loop)
							start = true;
						if (p->server->flags & 8) {
							p->net_send_u8(9, true);
							net_send_vector(p, pos, true);
							net_send_vector(p, target, true);
							net_send_vector(p, rotation, true);
							net_send_vector(p, p->mass.c_rotation, true);
							p->net_send(&segment, sizeof(segment), true);
							p->net_send(&step, sizeof(step), true);
							p->net_send(&start, sizeof(start), true);
							p->net_send_u32(e->uid, true);
						}
						found = true;
					}
				}
			}
		} else if (e->type & 0x200000) {
			monkey_bar_e *bar = (monkey_bar_e *)e;
			if ((e->type_user & 1) && now - bar->last_used_time > 0.35f && can_grab_monkey_bar(p, bar, &point)) {
				vec3_t delta = point - bar->get_world_pos();
				if (p->server->flags & 8) {
					p->net_send_u8(8, true);
					net_send_vector(p, delta, true);
					p->net_send_u32(e->uid, true);
				}
				found = true;
			}
		} else if ((e->type & 2) && (e->type_user & 0x10000) && p->on_ground) {
			activated_item_e *item = (activated_item_e *)e;
			if (item->mass.r_position.dist_squared(p->mass.r_position) < 3600.0f && (!item->activate_once || !item->is_activated)) {
				if (!(input & PI_LOOK) && (input & PI_UP) && !(input & PI_DOWN)) {
					if (p->server->flags & 8) {
						p->net_send_u8(6, true);
						p->net_send_u32(e->uid, true);
					}
					found = true;
				}
			}
		}
		e = spawn_search_get();
	}
	spawn_search_stop();
	if (p->state_id != 8 && find_grabbable_edge(p, &point, &edge)) {
		vec3_t delta = point - edge->get_world_pos();
		if (p->server->flags & 8) {
			p->net_send_u8(5, true);
			net_send_vector(p, delta, true);
			net_send_vector(p, p->mass.c_rotation, true);
			p->net_send_u32(edge->uid, true);
		}
	}
}

bool player_state_3_t::can_show_use_hint(actor_player_e *p, entity_t *e)
{
	bool found = false;
	if (e->type & 0x20) {
		if (((area_active_e *)e)->area_active.value) {
			bool inside = ((area_active_e *)e)->overlaps_entity(p);
			if ((e->type_user & 0x20) && ((area_switch_e *)e)->can_press()) {
				found = inside;
			} else if ((e->type_user & 0x80) && !((area_teleport_e *)e)->effect_type) {
				found = inside;
			} else if (e->type_user & 1) {
				if (((game_track_e *)e)->get_track_type() == 2) {
					bool loop;
					float y, height;
					bool level = ((game_track_e *)e)->can_enter_track(p, &y, &height, &loop);
					if (!loop && !level)
						found = inside;
				}
			}
		}
	} else if ((e->type & 2) && (e->type_user & 0x10000)) {
		activated_item_e *item = (activated_item_e *)e;
		if ((!item->activate_once || !item->is_activated) && item->mass.r_position.dist_squared(p->mass.r_position) < 3600.0f)
			found = true;
	}
	return found;
}

void player_state_3_t::update_idle_anim(actor_player_e *p)
{
	if (idle_time > 0.0f && talk_line > -1) {
		if (get_anim_time_left(p->model_inst, p->additive_anims) == 0.0f) {
			if (--talk_line >= 0) {
				p->restart_anims = true;
				p->request_additive_anim(13);
				switch (talks[talk_order][talk_line]) {
				case 0:
					p->play_voice("talkintomeA", 1.0f, false, false);
					break;
				case 1:
					p->play_voice("talkintomeB", 1.0f, false, false);
					break;
				case 2:
					p->play_voice("talkintomeC", 1.0f, false, false);
					break;
				}
			} else {
				idle_time = 0.0f;
			}
		}
	} else if (idle_time > 45.0f) {
		if (p->additive_state >= 12 && p->additive_state <= 14 && get_anim_time_left(p->model_inst, p->additive_anims) == 0.0f) {
			idle_time = 0.0f;
		} else if (p->additive_state < 12 || p->additive_state > 14) {
			int i = rand() % 3 + 12;
			p->request_additive_anim(i);
			if (i - 12 == 1 && p->held_weapon && p->held_weapon->weapon == 0) {
				talk_line = 2;
				talk_order = rand() % 6;
				switch (talks[talk_order][talk_line]) {
				case 0:
					p->play_voice("talkintomeA", 1.0f, false, false);
					break;
				case 1:
					p->play_voice("talkintomeB", 1.0f, false, false);
					break;
				case 2:
					p->play_voice("talkintomeC", 1.0f, false, false);
					break;
				}
			}
		}
	} else {
		p->request_additive_anim(1);
		talk_line = -1;
	}
}

void player_state_3_t::touch(actor_player_e *p, colldesc_t *desc)
{
	bool monster = false;
	bool kick = false;
	if ((desc->entity->type & 2) && (desc->entity->type_user & 0x20) && p->mass.stop_matcher.validate(desc->entity) && ((monst_base_e *)desc->entity)->can_react_to_player_contact())
		monster = true;
	if (p->additive_state == 4)
		kick = true;
	if (monster) {
		p->wanted_move_velocity.reset();
		p->move_velocity.reset();
		vec3_t dir, back;
		dir = p->get_world_pos() - ((object_e *)desc->entity)->get_world_pos();
		if (p->get_world_pos()[1] - p->mass.dimensions[1] - p->mass.dimensions_yred < ((object_e *)desc->entity)->get_world_pos()[1] + ((object_e *)desc->entity)->mass.dimensions[1] - ((object_e *)desc->entity)->mass.dimensions_yred) {
			float height = fabs(dir[1]);
			dir[1] = 0.0f;
			float length = sqrt(dir[0] * dir[0] + dir[2] * dir[2]);
			if (length < 0.001f) {
				ypr_2_cartes(&dir, p->mass.c_rotation);
				dir.negate();
			}
			dir.normalize();
			dir *= length + height;
		} else if (dir[1] > 0.0f) {
			dir[1] = 0.0f;
			dir.normalize();
			dir[1] = 1.0f;
			dir.normalize();
			vec3_t step = dir * 30.0f;
			vec3_t to = step + p->get_world_pos();
			if (phys_bound_test(p->server, p->get_world_pos(), to, p->mass.dimensions, &p->mass.coll_matcher, &p->mass.stop_matcher))
				dir.rotate_yaw(180.0f);
			if ((desc->entity->type & 2) && (desc->entity->type_user & 0x20)) {
				back[0] = -dir[0];
				back[1] = 0.0f;
				back[2] = -dir[2];
				((actor_base_e *)desc->entity)->take_damage(1, 3.0f, back, p, p);
				((monst_base_e *)desc->entity)->start_knockback(back, 350);
			}
		}
		if (dir[1] > 0.0f || (float)p->server->loc_time - p->push_end_time > 0.5 && p->push_velocity.length_squared() == 0.0f) {
			if (!kick)
				p->apply_push(dir, 400);
		}
	}
}
