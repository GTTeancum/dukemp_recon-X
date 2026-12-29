// Names: see the header.
#include "game/weapon_states.h"
#include "game/gen/monst_flying_e.h"
#include "game/gen/game_module_t.h"
#include <stdlib.h>
#include <math.h>
#include "game/gen/game_track_base_e.h"

monst_flying_e::monst_flying_e()
{
	gravity_disabled = true;
	yaw_only = true;
	rotation.set(0.0f, 0.0f, 0.0f);
}

monst_flying_e::~monst_flying_e()
{
}

void monst_flying_e::send_animation_state()
{
	bool send = sent_anim != anim || flags.resend;
	monst_base_e::send_animation_state();
	if (send)
		net_send(&rotation, sizeof(rotation), true);
}

bool monst_flying_e::has_reached_point(const vec3_t *point)
{
	if (flags.arrived) {
		flags.arrived = false;
		return true;
	}
	if (!point)
		point = &destination;
	if (point->dist_squared(get_world_pos()) < 1.0f)
		return true;
	return false;
}

void monst_flying_e::set_destination(const vec3_t &point)
{
	destination = point;
	if (track_enabled && current_track)
		current_track->project_point_to_track(&destination);
	flags.arrived = false;
	flags.moving = true;
	vec3_t delta = destination - mass.r_position;
	vec3_t direction = delta;
	if (delta.length_squared() > 0.0001) {
		if ((monst_type == 9 && !flags.turn_clear) || is_point_in_front(destination) || is_directly_above_or_below(destination)) {
			direction.normalize_fast();
			cartes_2_ypr(&rotation, direction);
			if (yaw_only) {
				if ((float)fabs(direction[0]) >= 0.01f || (float)fabs(direction[2]) >= 0.01f) {
					mass.c_rotation.set(0.0f, 0.0f, 0.0f);
					mass.c_rotation[1] = rotation[1];
				}
			} else {
				if ((float)fabs(direction[0]) >= 0.01f || (float)fabs(direction[2]) >= 0.01f)
					mass.c_rotation = rotation;
			}
			set_transforms_dirty();
		} else if (flags.turn_clear && anim != 13 && anim != 14 && state != 12 && state != 13) {
			if (!flags.alert && anim != 16 && anim != 6 && anim != 7)
				state = 12;
			else
				state = 13;
		} else {
			flags.moving = false;
			flags.arrived = true;
		}
		travel_speed = 0.0f;
		velocity.set(0.0f, 0.0f, 0.0f);
	} else {
		flags.moving = false;
		flags.arrived = true;
	}
	flags.resend = true;
}

void monst_flying_e::set_travel_velocity(float speed)
{
	velocity[0] = 0.0f;
	velocity[1] = 0.0f;
	velocity[2] = speed;
	velocity.rotate(rotation);
}

void monst_flying_e::set_vertical_velocity(float speed)
{
	velocity.set(0.0f, speed, 0.0f);
}

void monst_flying_e::set_forward_up_velocity(float forward, float up)
{
	velocity[0] = 0.0f;
	velocity[1] = 0.0f;
	velocity[2] = forward;
	velocity.rotate(mass.c_rotation);
	velocity[1] = up;
}

vec3_t monst_flying_e::choose_patrol_point(int index)
{
	vec3_t position;
	if (specify_path) {
		if (index == -1) {
			if (path_index + path_step == path_point_count || path_index + path_step < 0)
				path_step = -path_step;
			path_index += path_step;
		} else {
			path_index = index;
		}
		position = path_point[path_index];
	} else {
		float sign = (rand() & 1) ? 1.0f : -1.0f;
		position[0] = position[2] = (rand() & 511) * sign + home[0];
		position[1] = (rand() & 63) + home[1];
		if (track_enabled && current_track)
			current_track->project_point_to_track(&position);
	}
	return position;
}

void monst_flying_e::finish_turn()
{
	ypr_2_cartes(&rotation, mass.c_rotation);
	rotation[0] *= -1.0f;
	rotation[2] *= -1.0f;
	cartes_2_ypr(&rotation, rotation);
	mass.c_rotation = rotation;
	if (has_reached_point(0)) {
		if (flags.alert)
			state = 3;
		else
			state = 1;
	} else {
		set_destination(destination);
		if (flags.alert)
			state = 6;
		else
			state = 5;
	}
	last_track_rotation = mass.c_rotation;
	set_transforms_dirty();
}

void monst_flying_e::store_user_state(void *file)
{
	int version = 1;
	vfs_write(file, &version, 4);
	vfs_write(file, &rotation, 12);
	monst_base_e::store_user_state(file);
}

void monst_flying_e::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &rotation, 12);
	monst_base_e::restore_user_state(file);
}

void monst_flying_e::handle_net_message(unsigned char message)
{
	monst_base_e::handle_net_message(message);
	if (message == 0x81)
		net_receive(&rotation, sizeof(rotation));
}
