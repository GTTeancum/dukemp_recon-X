// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/monst_ground_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/game_track_base_e.h"
#include "game/gen/actor_player_e.h"
#include "p3/p3_collide.h"

monst_ground_e::monst_ground_e()
{
	gravity_disabled = false;
}

monst_ground_e::~monst_ground_e()
{
}

bool monst_ground_e::has_reached_point(const vec3_t *point)
{
	if (flags.arrived) {
		flags.arrived = false;
		return true;
	}
	if (!point)
		point = &destination;
	vec2_t a((*point)[0], (*point)[2]);
	vec2_t b(mass.r_position[0], mass.r_position[2]);
	a[0] -= b[0];
	float distance = a[0] * a[0];
	a[1] -= b[1];
	distance += a[1] * a[1];
	if (distance < 1.0f)
		return true;
	return false;
}

void monst_ground_e::set_destination(const vec3_t &point)
{
	destination = point;
	if (track_enabled && current_track)
		current_track->project_point_to_track(&destination);
	flags.arrived = false;
	flags.moving = true;
	vec3_t direction = destination - mass.r_position;
	direction[1] = 0.0f;
	if (direction[2] * direction[2] + direction[0] * direction[0] > 0.0001) {
		if (!is_point_in_front(destination)) {
			if (flags.turn_clear && !is_turning()) {
				if (flags.alert || anim == 16 || anim == 6 || anim == 7)
					state = 13;
				else
					state = 12;
			} else {
				flags.moving = false;
				flags.arrived = true;
			}
		} else {
			direction.normalize_fast();
			cartes_2_ypr(&mass.c_rotation, direction);
			set_transforms_dirty();
		}
		travel_speed = 0.0f;
		velocity.set(0.0f, 0.0f, 0.0f);
	} else {
		flags.moving = false;
		flags.arrived = true;
	}
}

void monst_ground_e::set_travel_velocity(float speed)
{
	velocity.set(0.0f, 0.0f, speed);
	velocity.rotate_yaw(mass.c_rotation[1]);
}

vec3_t monst_ground_e::choose_patrol_point(int n)
{
	vec3_t point;
	if (specify_path) {
		if (n == -1) {
			if (path_index + path_step == path_point_count || path_index + path_step < 0)
				path_step = -path_step;
			path_index += path_step;
		} else {
			path_index = n;
		}
		point = path_point[path_index];
	} else {
		float side = rand() & 1 ? 1.0f : -1.0f;
		float distance = (rand() & 0x1ff) * side;
		point[1] = 0.0f;
		point[0] = point[2] = distance + home[0];
		if (track_enabled && current_track)
			current_track->project_point_to_track(&point);
	}
	return point;
}

void monst_ground_e::strike_melee()
{
	tmatcher_t match;
	vec3_t size = mass.dimensions;
	vec3_t from = get_world_pos();
	vec3_t to;
	ypr_2_cartes(&to, mass.c_rotation);
	to *= melee_dist;
	to += from;
	match.reset_rules(false);
	match.accept_superset(2, 0, true);
	match.deny_superset(2, 0x400, false);
	match.deny_ptr(this);
	size[1] -= 25.0f;
	colldesc_t *hit = phys_bound_test(server, from, to, size, &match, &match);
	if (hit && hit->entity && (hit->entity->type & 2)) {
		((actor_base_e *)hit->entity)->take_damage(1, damage_melee, to - from, this, this);
		game_module->spawn_damage_effect(hit->entity, hit->local_pos, from - to);
	} else {
		punch_flash_time = 0.0f;
		if (swipe_sound) {
			snd_position(swipe_sound, get_world_pos());
			snd_play(swipe_sound);
		}
	}
}
