// State 4 of the player: walks onto another track. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/game_track_e.h"

void player_state_4_t::enter(actor_player_e *p, int previous)
{
	p->track_enabled = false;
	p->clear_movement(true);
}

void player_state_4_t::leave(actor_player_e *p, int next)
{
}

void player_state_4_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &p->approach_point, sizeof(p->approach_point));
	vfs_write(file, &p->walk_goal, sizeof(p->walk_goal));
	vfs_write(file, &p->pre_walk_rotation, sizeof(p->pre_walk_rotation));
	vfs_write(file, &p->track_segment, sizeof(p->track_segment));
	vfs_write(file, &p->track_enabled, sizeof(p->track_enabled));
}

void player_state_4_t::restore(actor_player_e *p, void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &p->approach_point, sizeof(p->approach_point));
	vfs_read(file, &p->walk_goal, sizeof(p->walk_goal));
	vfs_read(file, &p->pre_walk_rotation, sizeof(p->pre_walk_rotation));
	vfs_read(file, &p->track_segment, sizeof(p->track_segment));
	vfs_read(file, &p->track_enabled, sizeof(p->track_enabled));
}

// Angles of a direction, in place.

static inline void direction_to_angles(vec3_t *v)
{
	vec3_normalize(v);
	cartes_2_ypr(v, *v);
}

void player_state_4_t::think(actor_player_e *p)
{
	double dt = p->server->loc_tdelta;
	vec3_t pos, step, rotation, old[2];
	pos.set(p->mass.r_position[0], 0.0f, p->mass.r_position[2]);
	update_controls(p);
	update_slope_anims(p);
	p->set_height_scale(1.0f);
	p->camera_input_history->reset_history(false, false);
	if (p->current_track && p->current_track->get_track_type() == 2) {
		game_track_e *track = (game_track_e *)p->current_track;
		step = p->mass.c_rotation;
		ypr_2_cartes(&step, step);
		step *= p->get_player_cvar(0);
		step *= V_MIN(0.1f, dt);
		if (!p->track_enabled) {
			p->mass.c_rotation = p->approach_point - pos;
			direction_to_angles(&p->mass.c_rotation);
			if ((pos - (pos + step)).length_squared() >= (pos - p->approach_point).length_squared()) {
				p->track_enabled = true;
				old[0] = p->mass.r_position;
				track->align_actor_to_track(p);
				track->get_track_angles(p, &rotation);
				p->mass.r_position = old[0];
				vec3_t &first = track->route_point[0], &last = track->route_point[track->route_point_count - 1];
				if (last.dist_squared(p->approach_point) < first.dist_squared(p->approach_point))
					rotation[1] += 180.0f;
				ypr_2_cartes(&p->mass.c_rotation, rotation);
				step = p->mass.c_rotation * p->get_player_cvar(0);
				step *= V_MIN(0.1f, dt);
				cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
			}
			p->move_along_ground(step);
			p->request_main_anim(3);
		} else {
			p->current_track->constrain_track_move(p, &step);
			p->current_track->turn_along_move(p, step);
			if ((pos - (pos + step)).length_squared() > (pos - p->walk_goal).length_squared()) {
				step = p->walk_goal - pos;
				p->move_along_ground(step);
				p->current_track = 0;
			} else {
				p->move_along_ground(step);
				p->request_main_anim(3);
			}
		}
	}
	if (!p->current_track) {
		p->mass.c_rotation = p->pre_walk_rotation;
		p->set_state(3);
		p->request_main_anim(1);
	}
}

void player_state_4_t::physics(actor_player_e *p)
{
	p->apply_gravity();
}

void player_state_4_t::update_controls(actor_player_e *p)
{
	if (p->held_weapon)
		p->held_weapon->command &= ~WPF_FIRE;
	p->request_main_anim(3);
	p->request_additive_anim(1);
}

void player_state_4_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (desc->is_forward_contact && (desc->entity->type & 2) && (desc->entity->type_user & 0x20) && p->mass.stop_matcher.validate(desc->entity))
		((actor_base_e *)desc->entity)->take_damage(0, 100000.0f, p->get_world_velocity(), p, p);
}
