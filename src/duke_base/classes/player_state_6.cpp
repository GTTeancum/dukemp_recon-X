// State 6 of the player: on a ladder. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/actor_weap_pcannon_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/game_track_base_e.h"

void player_state_6_t::enter(actor_player_e *p, int previous)
{
	p->clear_movement(true);
	p->track_enabled = true;
	p->extra_rotation.set(0.0f, 0.0f, 0.0f);
	p->set_transforms_dirty();
	at_ladder_top = false;
}

void player_state_6_t::leave(actor_player_e *p, int next)
{
	p->extra_rotation.set(0.0f, 0.0f, 0.0f);
	p->set_transforms_dirty();
}

void player_state_6_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int ladder;
	if (p->target_ladder)
		ladder = p->target_ladder->uid;
	else
		ladder = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &ladder, sizeof(ladder));
}

void player_state_6_t::restore(actor_player_e *p, void *file)
{
	int version;
	int ladder;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &ladder, sizeof(ladder));
	spawn_search("s=%d?u=%d?t=%d?g=%d", p->sid, ladder, 0x20, 0x40);
	p->target_ladder = (area_ladder_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_6_t::think(actor_player_e *p)
{
	bool down = false;
	update_controls(p);
	p->set_height_scale(1.0f);
	if (!p->target_ladder)
		return;
	p->target_ladder->last_climb_time = p->server->loc_time;
	if (p->on_ground && (p->input_bits & PI_DOWN))
		down = true;
	bool inside = p->target_ladder->overlaps_entity(p);
	if (!down && inside) {
		if (p->current_track) {
			vec3_t rotation;
			bool forward = p->current_track->get_track_angles(p, &rotation);
			switch (p->target_ladder->type) {
			case 0:
				if (p->current_track->is_facing_track_forward(p)) {
					if (forward)
						p->extra_rotation[1] = -90.0f;
					else
						p->extra_rotation[1] = 90.0f;
				} else {
					if (!forward)
						p->extra_rotation[1] = -90.0f;
					else
						p->extra_rotation[1] = 90.0f;
				}
				p->set_transforms_dirty();
				break;
			case 2:
				rotation[1] -= 180.0f;
			case 1:
				p->mass.c_rotation = rotation;
				break;
			}
			p->set_transforms_dirty();
		}
		if (at_ladder_top && p->target_ladder->type && p->target_ladder->top_type == 1) {
			tmatcher_t matcher;
			vec3_t from, to, end;
			matcher.reset_rules(false);
			matcher.accept_superset(2, 0x20, true);
			matcher.accept_superset(0x100, 0, true);
			from.set(0.0f, p->mass.dimensions[1] + 0.1f, 0.0f);
			to.set(0.0f, p->mass.dimensions[1] + 0.1f, p->mass.dimensions[2] * 2.0f);
			p->mass.axial.matrix.mult_point(&from);
			p->mass.axial.matrix.mult_point(&to);
			if (!phys_ray_collide(p->server, from, to, &end, &matcher, &matcher)) {
				vec3_t size;
				size = p->mass.dimensions;
				size[1] *= 0.5f;
				matcher.reset_rules(false);
				matcher.accept_superset(0x100, 0, true);
				from.set(0.0f, p->mass.dimensions[1] * 0.5f, 0.0f);
				to.set(0.0f, p->mass.dimensions[1] * 0.5f, p->mass.dimensions[2] * 2.0f);
				p->mass.axial.matrix.mult_point(&from);
				p->mass.axial.matrix.mult_point(&to);
				if (phys_bound_collide(p->server, from, to, size, &end, &matcher, &matcher)) {
					// Error of the original: the node is not the description, get_data() is missing.
					colldesc_t *desc = (colldesc_t *)phys_collide_history(p->server)->get_first();
					if (desc) {
						p->edge_object = (object_e *)desc->entity;
						p->set_state(8);
					}
				}
			}
		}
	} else {
		p->set_state(3);
		p->target_ladder = 0;
		if (p->main_anim_state == 9)
			p->request_main_anim(1);
	}
}

void player_state_6_t::physics(actor_player_e *p)
{
}

// The movement on the ladder.
void player_state_6_t::update_controls(actor_player_e *p)
{
	vec3_t move(0.0f, 0.0f, 0.0f);
	double dt = p->server->loc_tdelta;
	unsigned int input = p->input_bits;
	unsigned int old_input = p->old_input_bits;
	p->request_main_anim(9);
	p->request_additive_anim(1);
	vec3_t view, range[2];
	move = get_side_move_dir(p, false, &view);
	if (move.length_squared() > 0.001) {
		p->mass.c_rotation = move;
		p->mass.c_rotation.normalize();
		cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
	}
	at_ladder_top = false;
	vec3_t top;
	top = vec3_t(0.0f, p->mass.dimensions[1], 0.0f);
	top[1] += p->get_world_pos()[1];
	if (p->target_ladder) {
		p->target_ladder->get_range(&range[0], &range[1]);
		p->target_ladder->update_transforms();
		p->target_ladder->mass.axial.matrix.mult_point(&range[1]);
		if (top[1] >= range[1][1])
			at_ladder_top = true;
	}
	move.set(0.0f, 0.0f, 0.0f);
	if (p->held_weapon && !(p->held_weapon->status & 4)) {
		if (!(input & PI_LOOK) && (input & PI_UP) && !(input & PI_DOWN)) {
			if (!at_ladder_top) {
				move[1] = 1.0f;
				p->request_main_anim(10);
			}
		} else if (!(input & PI_LOOK) && !(input & PI_UP) && (input & PI_DOWN)) {
			move[1] = -1.0f;
			p->request_main_anim(11);
		}
	}
	move *= p->get_player_cvar(0) * 0.5f;
	move *= V_MIN(0.1f, dt);
	if (move.length_squared() > 0.0001)
		p->move_along_ground(move);
	if (p->held_weapon) {
		p->held_weapon->command &= ~WPF_FIRE;
		bool fire = (input & PI_FIRE) != 0;
		if (p->held_weapon->weapon == 1)
			fire |= (input & PI_FIRE2) != 0;
		if (fire && !p->pending_weapon && (p->held_weapon && p->held_weapon->get_classname() == classname_actor_weap_pcannon || move.length_squared() < 0.0001))
			p->held_weapon->command |= WPF_FIRE;
	}
	if ((input & PI_JUMP) && !(old_input & PI_JUMP))
		try_jump(p);
	if (p->target_ladder) {
		if ((input & PI_LEFT || input & PI_RIGHT) && p->target_ladder->type) {
			move = get_side_move_dir(p, false, &range[0]);
			move.normalize();
			vec3_t forward(0.0f, 0.0f, 1.0f);
			vec3_t &facing = range[0];
			p->mass.axial.matrix.mult_vector(&facing, forward);
			move = facing + move;
			if (move.length_squared() < 0.1f) {
				p->set_state(3);
				p->skip_anim_blend = true;
			}
		}
	}
}

// On a ladder whose type is not 0 the direction is the opposite of the one the player faces.
void player_state_6_t::get_fire_dir(actor_player_e *p, vec3_t *dir)
{
	if (p->target_ladder && p->target_ladder->type) {
		ypr_2_cartes(dir, p->mass.c_rotation);
		dir->negate();
	} else {
		player_state_t::get_fire_dir(p, dir);
	}
}

void player_state_6_t::get_fire_origin(actor_player_e *p, vec3_t *pos)
{
	if (p->target_ladder && p->target_ladder->type) {
		pos->set(0.0f, (p->mass.dimensions[1] * 0.5f), -p->mass.dimensions[2]);
		p->mass.axial.matrix.mult_point(pos);
		return;
	}
	player_state_t::get_fire_origin(p, pos);
}
