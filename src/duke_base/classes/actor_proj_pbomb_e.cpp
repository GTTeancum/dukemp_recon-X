// Names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/actor_proj_pbomb_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/map_settings_e.h"
#include "game/api.h"
#include "p3/if_mm.h"
#include "p3/if_rend.h"
#include "game/map_resources.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "pmd/engine_inline.h"
#include "p3/p3_defs.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/game_module_t.h"
#include "game/gen/monst_base_e.h"
#include "game/monst_types.h"
#include "game/give_types.h"

const char *classname_actor_proj_pbomb = "actor_proj_pbomb";

actor_proj_pbomb_e::actor_proj_pbomb_e()
{
	gravity_disabled = false;
	bounced = false;
	landed = false;
	apply_gravity_next_step = true;
	spin.set(-360.0f, 0.0f, 0.0f);
	angles.set(0.0f, 0.0f, 0.0f);
	rest_rotation.set(0.0f, 0.0f, 0.0f);
	detonation_pending = false;
	bounce_sound = 0;
	next_bomb_group = 0;
	bomb_count = 0;
	damage_radius = 150.0f;
	bounce_fast = 0.5f;
	bounce_slow = 0.4f;
	damage = 45.0f;
	was_overlapping_player = true;
}

actor_proj_pbomb_e::~actor_proj_pbomb_e()
{
}

void actor_proj_pbomb_e::init()
{
	actor_projectile_e::init();
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(0x200000, 0x400, false);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x80, false);
	mass.stop_matcher.deny_superset(2, 0x80, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	if (snd_new)
		bounce_sound = snd_new("sounds/e01/weap/pipe_hit.ogg", 1, server);
	mass.dimensions.set(5.0f, 5.0f, 5.0f);
	gravity_force.set(0.0f, -(float)atof(cvar_get("g_gravity")->get_value()), 0.0f);
	gravity_force *= 33.3f;
	map_settings_e *settings = game_module->get_map_settings(server);
	if (settings)
		gravity_force *= settings->gravity_scale * 0.01f;
}

void actor_proj_pbomb_e::c_handler()
{
	actor_player_e *player = game_module->get_local_player(0);
	actor_projectile_e::c_handler();
	if (detonation_pending == true) {
		detonate();
		return;
	}
	if (player) {
		update_transforms();
		player->update_transforms();
		mass.bbox.transform(&mass.axial.matrix);
		player->mass.bbox.transform(&player->mass.axial.matrix);
		if (player->mass.bbox.intersect_trans(&mass.bbox) || player->mass.bbox.overlap_trans(&mass.bbox)
			|| mass.bbox.intersect_trans(&player->mass.bbox) || mass.bbox.overlap_trans(&player->mass.bbox)) {
			if (!was_overlapping_player) {
				player->send_give_event(GIVE_AMMO, 1, 1, true, true);
				srv_kill(server, this);
			}
			was_overlapping_player = true;
		} else
			was_overlapping_player = false;
	}
	if (mass.position_velocity.length_squared() < 0.001f)
		on_ground = true;
	else
		on_ground = false;
}

void actor_proj_pbomb_e::touch(colldesc_t *c)
{
	if (bounced)
		return;
	actor_projectile_e::touch(c);
	if (!mass.stop_matcher.validate(c->entity))
		return;
	vec3_t &velocity = mass.position_velocity;
	probe = velocity;
	float dt = (float)server->loc_tdelta;
	vec3_t n;
	n[0] = 0.0f;
	n[1] = 1.0f;
	n[2] = 0.0f;
	vec3_t up(0.0f, 1.0f, 0.0f);
	if (dt == 0.0f)
		return;
	landed = true;
	rest_rotation.set(0.0f, 0.0f, 0.0f);
	entity_t *entity = c->entity;
	if (entity->type & 0x100) {
		vec3_t incoming = velocity;
		get_contact_normal(c, &n);
		if (n.length_squared() < 0.5f) {
			vec3_t position = get_world_pos();
			vec4_t normal;
			float dist;
			if (!find_plane(entity, &position, &normal, &dist)) {
				ignore_contact(entity, 0.3f, true, false);
				return;
			}
			n.set(normal[0], normal[1], normal[2]);
			n.normalize();
			mass.r_position += n;
			apply_gravity_next_step = false;
			rest_rotation = up - n * vec3_dot(n, up);
			cartes_2_ypr(&rest_rotation, rest_rotation);
			return;
		}
		rest_rotation = up - n * vec3_dot(n, up);
		cartes_2_ypr(&rest_rotation, rest_rotation);
		float dot = vec3_dot(n, incoming * -1.0f);
		bounce_velocity = n * 2.0f * dot + incoming;
		float speed = bounce_velocity.length();
		if (speed > 200.0f) {
			bounce_velocity *= bounce_fast;
			landed = false;
		} else
			bounce_velocity *= bounce_slow;
		if (bounce_velocity.length() > 50.0f) {
			bounced = true;
			if (bounce_sound) {
				snd_position(bounce_sound, get_world_pos());
				float volume = 1.0f;
				if (speed < 200.0f)
					volume = speed * 0.003f;
				else
					alert_monsters(250000.0f);
				snd_volume(bounce_sound, volume);
				snd_play(bounce_sound);
			}
		}
	} else if (entity->type & 2) {
		if ((entity->type_user & 0x20) && mass.position_velocity.length_squared() >= 20000.0f) {
			monst_base_e *monster = (monst_base_e *)entity;
			monst_alert_t alert;
			alert.kind = 1;
			alert.position = get_world_pos();
			monster->receive_alert(&alert);
		}
		get_contact_normal(c, &n);
		if (n.length_squared() < 0.5f) {
			vec3_t position = get_world_pos();
			vec4_t normal;
			float dist;
			if (!get_container_contact(entity, &position, &normal, &dist)) {
				ignore_contact(entity, 0.3f, true, false);
				return;
			}
			n.set(normal[0], normal[1], normal[2]);
			n.normalize();
			mass.r_position += n;
			apply_gravity_next_step = false;
			return;
		}
		vec3_t incoming = velocity;
		float dot = vec3_dot(n, incoming * -1.0f);
		bounce_velocity = n * 2.0f * dot + incoming;
		if (bounce_velocity.length() > 200.0f) {
			bounce_velocity *= bounce_fast;
			landed = false;
		} else
			bounce_velocity *= bounce_slow;
		if (bounce_velocity.length() > 50.0f)
			bounced = true;
	}
	if (!bounced) {
		apply_gravity_next_step = false;
		velocity.set(0.0f, 0.0f, 0.0f);
	}
}

void actor_proj_pbomb_e::trigger_detonation()
{
	detonation_pending = true;
}

void actor_proj_pbomb_e::detonate()
{
	if (pending_signal)
		return;
	apply_blast_damage(damage_radius, damage, 0);
	alert_monsters(2250000.0f);
	if (!bomb_count)
		bomb_count = 1;
	entity_t *entity = game_module->spawn_unsaved_entity(server, classname_actor_explo, 0);
	if (entity) {
		if (strcmp("actor_explo", entity->get_classname()) == 0) {
			actor_explo_e *explo = (actor_explo_e *)entity;
			explo->set_explosion_type("Effect 1");
			explo->mass.r_position = mass.r_position;
			explo->effect_scale = (bomb_count - 1) * 0.5f + 1.0f;
			explo->explosion_count = bomb_count;
		}
		entity->init();
	}
	entity = game_module->spawn_unsaved_entity(server, classname_actor_debris, 0);
	if (entity) {
		if (strcmp("actor_debris", entity->get_classname()) == 0) {
			actor_debris_e *debris = (actor_debris_e *)entity;
			debris->set_debris_type("metal");
			debris->set_debris_value("force_multiplier", 3.0f);
			debris->set_debris_value("amount_min", 5.0f);
			debris->set_debris_value("amount_max", 8.0f);
			debris->set_debris_value("scale_min", 0.4f);
			debris->set_debris_value("scale_max", 0.6f);
			debris->set_debris_value("flare_deg", 360.0f);
			debris->mass.r_position = get_world_pos();
		}
		entity->init();
	}
	if (!replicated)
		srv_kill(server, this);
}

void actor_proj_pbomb_e::physics()
{
	float dt = (float)server->loc_tdelta;
	if (bounced == true) {
		set_bounce_spin();
		bounced = false;
		mass.position_velocity = bounce_velocity;
	}
	if (apply_gravity_next_step == true)
		insert_gravity_force();
	apply_gravity_next_step = true;
	if (angles[0] != 0.0f) {
		angles[0] = (float)fmod(angles[0], 360.0f);
		if (angles[0] < 0.0f)
			angles[0] += 360.0f;
	}
	if (landed == true) {
		spin -= spin * (dt * 15.0f);
		if (spin.length() < 10.0f) {
			float turn = 0.0f;
			dt *= 360.0f;
			if (angles[0] >= 0.0f && angles[0] < 90.0f) {
				turn = -dt;
				if (turn < -angles[0])
					turn = -angles[0];
			} else if (angles[0] >= 90.0f && angles[0] < 180.0f) {
				turn = dt;
				if (turn > 180.0f - angles[0])
					turn = 180.0f - angles[0];
			} else if (angles[0] >= 180.0f && angles[0] < 270.0f) {
				turn = -dt;
				if (turn < -(angles[0] - 180.0f))
					turn = -(angles[0] - 180.0f);
			} else if (angles[0] >= 270.0f && angles[0] < 360.0f) {
				turn = dt;
				if (turn > 360.0f - angles[0])
					turn = 360.0f - angles[0];
			}
			angles[0] += turn;
		} else
			angles += spin * dt;
		set_transforms_dirty();
	} else
		angles += spin * dt;
	mass.c_rotation = angles;
	if (landed == true) {
		if (rest_rotation[0] == 0.0f && rest_rotation[2] == 0.0f)
			mass.c_rotation[1] = rest_yaw;
		else
			mass.c_rotation += rest_rotation;
	} else
		mass.c_rotation[1] = rest_yaw;
	apply_ignored_contacts(&mass.coll_matcher);
	apply_ignored_contacts(&mass.stop_matcher);
	entity_base_t *owner = find_shooter_shield();
	if (owner) {
		mass.coll_matcher.deny_ptr(owner);
		mass.stop_matcher.deny_ptr(owner);
	}
}

void actor_proj_pbomb_e::set_bounce_spin()
{
	vec3_t bottom(0.0f, 0.0f, -2.0f);
	mult_point_matrix(&bottom, &bottom, &mass.axial.matrix, 1, 12, 12);
	vec3_t top(0.0f, 0.0f, 2.0f);
	mult_point_matrix(&top, &top, &mass.axial.matrix, 1, 12, 12);
	vec3_t from = bottom;
	vec3_t hit;
	vec3_t to(0.0f, 0.0f, 0.0f);
	to = from + probe * 2.0f;
	phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.stop_matcher);
	float bottom_distance;
	if (phys_collide_history(server)->get_first())
		bottom_distance = from.dist(hit);
	else
		bottom_distance = 10000.0f;
	from = top;
	to = from + probe * 2.0f;
	phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.stop_matcher);
	float top_distance;
	if (phys_collide_history(server)->get_first())
		top_distance = from.dist(hit);
	else
		top_distance = 10000.0f;
	if (bottom_distance < top_distance)
		spin.set(360.0f, 0.0f, 0.0f);
	else
		spin.set(-360.0f, 0.0f, 0.0f);
}

void actor_proj_pbomb_e::insert_gravity_force()
{
	object_e::force_insert(gravity_force, (float)server->loc_tdelta);
}

void actor_proj_pbomb_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	if (game_module->get_debug_level()) {
		matrix_t m;
		vec3_t rotation;
		vec3_t last;
		vec3_t point;
		int i, j;

		m.unify();
		m.translate(get_world_pos());
		rend_push_mult(&m, &m);
		rend_set_projection_type((projection_mode_t)1);
		for (i = 0; i <= 360; i += 30) {
			last.set(0.0f, 0.0f, damage_radius);
			rotation.set(0.0f, i, 0.0f);
			last.rotate(rotation);
			for (j = 30; j <= 360; j += 30) {
				point.set(0.0f, 0.0f, damage_radius);
				rotation.set(j, i, 0.0f);
				point.rotate(rotation);
				rend_line_plain(0xff00ff, point, last);
				last = point;
			}
		}
		for (i = 0; i <= 360; i += 30) {
			last.set(0.0f, 0.0f, damage_radius);
			rotation.set(i, 0.0f, 0.0f);
			last.rotate(rotation);
			for (j = 30; j <= 360; j += 30) {
				point.set(0.0f, 0.0f, damage_radius);
				rotation.set(i, j, 0.0f);
				point.rotate(rotation);
				rend_line_plain(0xff00ff, point, last);
				last = point;
			}
		}
		rend_pop();
	}
	if (game_module->get_debug_level() > 2) {
		matrix_t m;
		m.unify();
		rend_push_mult(&m, &m);
		vec3_t from(0.0f, 0.0f, -20.0f);
		mult_point_matrix(&from, &from, &mass.axial.matrix, 1, 12, 12);
		vec3_t to(0.0f, 0.0f, 20.0f);
		mult_point_matrix(&to, &to, &mass.axial.matrix, 1, 12, 12);
		rend_set_projection_type((projection_mode_t)1);
		rend_line_plain(0xffff, from, to);
		rend_pop();
	}
}

void actor_proj_pbomb_e::launch_with_velocity(const vec3_t &velocity)
{
	actor_proj_damage_e::launch_with_velocity(velocity);
	vec3_t dir = velocity;
	dir.normalize();
	cartes_2_ypr(&dir, dir);
	rest_yaw = dir[1];
}

void actor_proj_pbomb_e::store_user_state(void *file)
{
	int version = 1;
	actor_proj_damage_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &angles, 12);
	vfs_write(file, &spin, 12);
	vfs_write(file, &rest_yaw, 4);
	vfs_write(file, &landed, 1);
	vfs_write(file, &rest_rotation, 12);
	vfs_write(file, &was_overlapping_player, 1);
}

void actor_proj_pbomb_e::restore_user_state(void *file)
{
	actor_proj_damage_e::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &angles, 12);
	vfs_read(file, &spin, 12);
	vfs_read(file, &rest_yaw, 4);
	vfs_read(file, &landed, 1);
	vfs_read(file, &rest_rotation, 12);
	vfs_read(file, &was_overlapping_player, 1);
}

void actor_proj_pbomb_e::destroy()
{
	actor_projectile_e::destroy();
	if (bounce_sound) {
		snd_delete(bounce_sound);
	}
	bounce_sound = 0;
}

// Folded by the linker with the copy of actor_proj_homing_grenade_e (0x44670).
bool actor_proj_pbomb_e::find_plane(entity_t *entity, vec3_t *pos, vec4_t *plane, float *dist)
{
	if (!entity)
		return false;
	if ((entity->type & 0x100) != 0x100)
		return false;
	world_e *world = (world_e *)entity;
	if (!world->mesh_item)
		return false;
	world->mass.axial.inverse.mult_point(pos);
	*dist = 100000.0f;
	bool found = false;
	c_item_t *item = world->mesh_item;
	if (!item)
		return false;
	mesh_table_t *data = (mesh_table_t *)item->get_mem_fix();
	if (!data)
		return false;
	unsigned int count = data->count;
	for (unsigned int i = 0; i < count; i++) {
		mesh_t *mesh = data->meshes[i];
		if (!mesh || !mesh->always)
			continue;
		float d = get_plane_dist(*pos, mesh->plane);
		if (!(d < *dist) || pos->dist(mesh->center) > mesh->radius || mesh->plane[1] < 0.0f)
			continue;
		*dist = d;
		*plane = mesh->plane;
		found = true;
	}
	world->mesh_item->unfix(1);
	return found;
}
