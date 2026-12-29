// State 12 of the player: jetpack. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_jetpack_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include <math.h>

void player_state_12_t::enter(actor_player_e *p, int previous)
{
	p->gravity_disabled = true;
	p->mass.position_velocity += p->move_velocity;
	p->move_velocity.set(0.0f, 0.0f, 0.0f);
	p->wanted_move_velocity.set(0.0f, 0.0f, 0.0f);
	jetpack = p->jetpack_actor;
	if (jetpack)
		jetpack->extend_rockets();
	next_burn_time = 0.0f;
	velocity.set(0.0f, 0.0f, 0.0f);
	bounce.set(0.0f, 0.0f, 0.0f);
	height2 = 0.0f;
}

void player_state_12_t::leave(actor_player_e *p, int next)
{
	p->gravity_disabled = false;
}

void player_state_12_t::store(actor_player_e *p, void *file)
{
}

void player_state_12_t::restore(actor_player_e *p, void *file)
{
}

void player_state_12_t::think(actor_player_e *p)
{
	if (bounce.length_squared() > 0.0001f) {
		p->mass.position_velocity = bounce;
		bounce.set(0.0f, 0.0f, 0.0f);
	}
	update_controls(p);
	p->set_height_scale(1.0f);
	if (p->push_velocity.length_squared() > 0.001f)
		p->move_along_ground(p->push_velocity * p->server->loc_tdelta);
	if ((float)p->server->loc_time >= next_burn_time) {
		vec3_t from(0.0f, 0.0f, -35.0f);
		vec3_t to(0.0f, -100.0f, -35.0f);
		tmatcher_t matcher;
		p->mass.axial.matrix.mult_point(&to);
		p->mass.axial.matrix.mult_point(&from);
		matcher.reset_rules(false);
		matcher.accept_superset(2, 0x20, true);
		colldesc_t *hit = phys_ray_test(p->server, from, to, &matcher, &matcher);
		if (hit)
			((actor_base_e *)hit->entity)->take_damage(8, 40.0f, vec3_t(0.0f, 0.0f, 0.0f), p, p);
		next_burn_time = (float)p->server->loc_time + 0.5f;
	}
}

void player_state_12_t::physics(actor_player_e *p)
{
	vec3_t gravity;
	game_module->get_gravity_force(p, &gravity);
	p->force_insert(gravity, p->server->loc_tdelta);
	velocity = p->mass.position_velocity;
}

// Lift that keeps the jetpack above the ground; -1: too high.

void player_state_12_t::update_controls(actor_player_e *p)
{
	vec3_t dir;
	dir[2] = dir[1] = dir[0] = 0.0f;
	float gravity = 1.0f;
	unsigned int input = p->input_bits;
	unsigned int old_input = p->old_input_bits;
	p->request_main_anim(17);
	p->request_additive_anim(1);
	vec3_t view;
	dir = get_side_move_dir(p, false, &view);
	vec3_t speed;
	speed = vec3_t(p->mass.position_velocity[0], 0.0f, p->mass.position_velocity[2]);
	float length = speed.length();
	ypr_2_cartes(&speed, view);
	speed *= length;
	if (jetpack)
		jetpack->thrust = 0;
	dir.normalize();
	if (dir.length_squared() > 0.001) {
		p->force_insert(dir * p->mass.weight * p->get_player_cvar(17), p->get_tdelta());
		if (jetpack)
			jetpack->thrust |= 2;
		cartes_2_ypr(&p->mass.c_rotation, dir);
	} else {
		vec3_t brake(p->mass.position_velocity[0], 0.0f, p->mass.position_velocity[2]);
		if (brake.length_squared() > 2500.0f) {
			brake.negate();
			p->force_insert(brake * 0.4f * p->mass.weight, p->get_tdelta());
		}
	}
	if (game_module->get_map_settings(p->server))
		gravity = game_module->get_map_settings(p->server)->gravity_scale * 0.01f;
	if (!(input & PI_LOOK) && (input & PI_UP) && !(input & PI_DOWN)) {
		p->force_insert(vec3_t(0.0f, p->get_player_cvar(16), 0.0f) * p->mass.weight * gravity, p->get_tdelta());
		if (jetpack)
			jetpack->thrust |= 1;
	} else {
		float lift = get_hover_lift(p);
		if (lift > -1.0f)
			p->force_insert(vec3_t(0.0f, lift, 0.0f) * gravity, p->get_tdelta());
		else
			p->force_insert(vec3_t(0.0f, p->get_player_cvar(15), 0.0f) * p->mass.weight * gravity, p->get_tdelta());
	}
	if (p->held_weapon) {
		p->held_weapon->command &= ~WPF_FIRE;
		bool fire = (input & PI_FIRE) != 0;
		if (p->held_weapon->weapon == 1)
			fire |= (input & PI_FIRE2) != 0;
		if (fire && !p->pending_weapon)
			p->held_weapon->command |= WPF_FIRE;
	}
	vec3_t part[2];
	part[0].set(p->mass.position_velocity[0], 0.0f, p->mass.position_velocity[2]);
	part[1].set(0.0f, p->mass.position_velocity[1], 0.0f);
	for (int i = 0; i < 2; i++) {
		float limit = p->get_player_cvar(18);
		if (part[i].length() >= limit) {
			part[i].normalize();
			part[i] *= p->get_player_cvar(18);
		}
	}
	p->mass.position_velocity.set(part[0][0], part[1][1], part[0][2]);
	if (fabs(part[1][1]) >= p->get_player_cvar(18) * 0.95f)
		p->camera_input_history->add(p, p->mass.position_velocity[1] * 0.8f);
	if ((input & PI_JUMP) && !(old_input & PI_JUMP)) {
		p->live_stats->power[0] = 0.0f;
		p->set_state(3);
	}
}

float player_state_12_t::get_hover_lift(actor_player_e *p)
{
	float lift = -1.0f;
	vec3_t pos = p->get_world_pos();
	vec3_t from, to;
	from = pos;
	to = pos;
	vec3_t end;
	if (p->mass.position_velocity[1] < 0.0f) {
		float fall = fabs(p->mass.position_velocity[1]);
		to[1] = pos[1] - V_MAX(p->mass.dimensions[1], fall);
	} else {
		to[1] = pos[1] - p->mass.dimensions[1];
	}
	height2 = 99999.0f;
	colldesc_t *hit = phys_ray_test(p->server, from, to - vec3_t(0.0f, 100.0f, 0.0f), &p->mass.stop_matcher, &p->mass.stop_matcher);
	if (hit)
		height2 = (hit->local_pos - p->get_world_pos()).length_squared();
	hit = phys_bound_test(p->server, from, to, p->mass.dimensions, &p->mass.stop_matcher, &p->mass.stop_matcher);
	if (hit) {
		if ((hit->local_pos - p->get_world_pos()).length_squared() < 2500.0f)
			lift = p->get_player_cvar(15) * p->mass.weight * 1.5f;
		else
			lift = p->get_player_cvar(15) * p->mass.weight * 2.0f;
		to = pos + vec3_t(0.0f, p->mass.dimensions[1], 0.0f);
		if (phys_bound_collide(p->server, from, to, p->mass.dimensions, &end, &p->mass.stop_matcher, &p->mass.stop_matcher))
			return lift * 0.745f;
	}
	return lift;
}

void player_state_12_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (desc->entity->type & 0x100) {
		vec3_t normal(desc->plane[0], desc->plane[1], desc->plane[2]);
		normal.normalize();
		bounce = velocity;
		bounce += normal * velocity.length() * 2.0f;
		bounce.normalize();
		bounce *= velocity.length() * 0.5f;
	}
}

float player_state_12_t::power_rate(actor_player_e *p, int power)
{
	float rate = 1.0f;
	if (power == 0 && height2 < 20000.0f)
		rate = 2.0f;
	return rate;
}
