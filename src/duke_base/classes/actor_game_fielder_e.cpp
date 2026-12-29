

// Names: see the header.
#include <math.h>
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/game_material.h"
#include "game/game_types.h"
#include "game/gen/actor_camera_e.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/actor_game_fielder_e.h"
#include "game/gen/game_track_base_e.h"
#include "game/gen/game_module_t.h"
#include "plugins/p3_inl.h"
#include "p3/if_material.h"
#include "p3/if_decal.h"

actor_game_fielder_e::actor_game_fielder_e()
{
	type_user |= 0x10;
	strcpy(name, "actor_game_fielder");
	mass.physics = 1;
	mass.steady = 0;
	has_move_contact = false;
	shadow_width = 0.0f;
	shadow_alpha = 1.0f;
	shadow_decal = 0;
	ground_effect_decal = 0;
	is_view_active = false;
	last_visible_time = 0.0f;
	reset_track_state();
	have_pre_draw = 1;
	track_segment = 0;
	track_step = 0;
	field_b54 = 0;
	last_dust_check_time = 0.0f;
	track_enabled = true;
	camera_distance_scale = 1.0f;
}

actor_game_fielder_e::~actor_game_fielder_e()
{
}

void actor_game_fielder_e::reset_track_state()
{
	camera_lead.set(0.0f, 0.0f, 0.0f);
	last_track_origin.set(0.0f, 0.0f, 0.0f);
	last_track_rotation.set(0.0f, 0.0f, 0.0f);
	track_segment = -3;
	track_step = -3;
	current_track = 0;
	previous_track = 0;
	camera_track = 0;
}

void actor_game_fielder_e::c_handler()
{
	actor_mover_e::c_handler();
	clear_shadow_decals();
	check_ground();
	update_track();
}

void actor_game_fielder_e::init()
{
	actor_mover_e::init();
	reset_track_state();
	update_track();
}

void actor_game_fielder_e::destroy()
{
	actor_model_e::destroy();
	if (shadow_decal) {
		decal_remove_single(server, (decal_e *)shadow_decal);
	}
	shadow_decal = 0;
	if (ground_effect_decal) {
		decal_remove_single(server, (decal_e *)ground_effect_decal);
	}
	ground_effect_decal = 0;
}

void actor_game_fielder_e::physics()
{
	actor_mover_e::physics();
}

void actor_game_fielder_e::draw(const vec3_t &camera)
{
	actor_mover_e::draw(camera);
	if (rend_sphere_visible(get_world_pos(), mass.bsphere.radius * 3.0f)) {
		is_view_active = true;
		last_visible_time = (float)server->loc_time;
	}
	if ((float)server->loc_time - last_visible_time > 10.0)
		is_view_active = false;
}

void actor_game_fielder_e::check_ground()
{
	if (is_view_active) {
		actor_mover_e::check_ground();
	} else {
		on_ground = true;
	}
}

void actor_game_fielder_e::clear_shadow_decals()
{
	if (shadow_decal) {
		decal_remove_single(server, (decal_e *)shadow_decal);
	}
	shadow_decal = 0;
	if (ground_effect_decal) {
		decal_remove_single(server, (decal_e *)ground_effect_decal);
	}
	ground_effect_decal = 0;
}

void actor_game_fielder_e::place_shadow_decals()
{
	tmatcher_t match;
	game_material_t *ground = 0;
	static cvar_t *shadows = cvar_get("g_shadows");
	if (shadow_decal)
		decal_remove_single(server, (decal_e *)shadow_decal);
	shadow_decal = 0;
	if (ground_effect_decal)
		decal_remove_single(server, (decal_e *)ground_effect_decal);
	ground_effect_decal = 0;
	if (game_module->get_effects_level() <= 0)
		return;
	if (shadows && v_atoi(shadows->value) && is_view_active && model_enabled && shadow_width > 0.0f && draw_enabled) {
		vec3_t from, to;
		from = get_world_pos() - vec3_t(0.0f, mass.dimensions[1], 0.0f);
		to = from - vec3_t(0.0f, 125.0f, 0.0f);
		decal_params_t params;
		params.color_1 = ((char)(shadow_alpha * 255.0f) << 24) | 0xffffff;
		params.color_2 = 0xffffff;
		params.width = shadow_width;
		params.height = shadow_width * 1.5f;
		params.up.set(0.0f, 1.0f, 0.0f);
		params.max_surface_angle = 60.0f;
		params.projection_depth_scale = 0.75f;
		game_module->get_no_decal_materials(&params.no_decal_materials, &params.no_decal_count);
		match.reset_rules(false);
		match.accept_any(0x100, 0, true);
		match.deny_superset(0x100, 0x10000, false);
		match.deny_superset(0x100, 0x20000, false);
		shadow_decal = decal_place(server, from, to, &match, get_shadow_script(), &params, 0, -1.0f);
		from = get_world_pos() + vec3_t(0.0f, mass.dimensions[1], 0.0f);
		to = from - vec3_t(0.0f, mass.dimensions[1] * 2.0f, 0.0f);
		match.reset_rules(false);
		match.accept_superset(0x200000, 0x400, true);
		colldesc_t *hit = phys_ray_test(server, from, to, &match, &match);
		if (hit) {
			vdatalist_t *history = phys_collide_history(server);
			if (history) {
				for (vdatalist_t::node_t *node = history->get_first(); node && !ground; node = history->get_next(node)) {
					colldesc_t *desc = (colldesc_t *)vdatalist_t::get_data(node);
					if (desc->entity && (desc->entity->type & 0x100))
						ground = (game_material_t *)material_get_data(desc->material_idx);
				}
			}
			int *materials = (int *)mem_sys_alloc(params.no_decal_count * sizeof(int));
			memcpy(materials, params.no_decal_materials, params.no_decal_count * sizeof(int));
			for (int i = 0; i < params.no_decal_count; i++) {
				if (params.no_decal_materials[i] == ground->index)
					materials[i] = -1;
			}
			params.no_decal_materials = materials;
			if (ground->surface_decal.get_length() > 0)
				ground_effect_decal = decal_place(server, from, to, &match, ground->surface_decal.get_text(), &params, 0, -1.0f);
			mem_sys_free(materials);
		}
	}
}

void actor_game_fielder_e::pre_draw()
{
	entity_t::pre_draw();
	if (shadow_width > 0.0f && model_enabled && draw_enabled) {
		place_shadow_decals();
	}
}

void actor_game_fielder_e::update_track()
{
	if (track_enabled && !is_suspended) {
		update_transforms();
		get_world_pos();
		int moved = (last_track_origin - mass.r_position).length_squared() > 0.0001;
		int turned = (last_track_rotation - mass.c_rotation).length_squared() > 1.0f;
		if ((moved || turned || !current_track) && track_enabled) {
			select_track();
			align_to_track();
			last_track_origin = mass.r_position;
			last_track_rotation = mass.c_rotation;
		}
	}
}

void actor_game_fielder_e::select_track()
{
	game_track_base_e *found = 0, *candidate = 0;
	int count = 0;
	float best;
	bool outside = false;
	game_track_base_e *track;
	vec3_t pos;
	previous_track = current_track;
	if (track_enabled) {
		if (!current_track || current_track->get_track_type() != 2) {
			spawn_search("s=%d?t=%d?Y=%d", sid, 0x20, 1);
			for (track = (game_track_base_e *)spawn_search_get(); track; track = (game_track_base_e *)spawn_search_get()) {
				bool inside = track->can_enter_track(this, 0, 0, &outside);
				if (track->area_active.value && inside && !outside) {
					candidate = track;
					count++;
					if (track->overlaps_entity(this)) {
						found = track;
						if (track == current_track)
							break;
					}
				}
			}
			spawn_search_stop();
		}
		if (!found) {
			if (current_track)
				return;
			if (count == 1 && candidate) {
				found = candidate;
			} else {
				spawn_search("s=%d?t=%d?Y=%d", sid, 0x20, 1);
				for (track = (game_track_base_e *)spawn_search_get(); track; track = (game_track_base_e *)spawn_search_get()) {
					bool inside = track->can_enter_track(this, 0, 0, &outside);
					if (track->area_active.value && inside && !outside) {
						pos = mass.r_position;
						track->project_point_to_track(&pos);
						float dist = pos.dist_squared(mass.r_position);
						if (!found || dist < best) {
							best = dist;
							found = track;
						}
					}
				}
				spawn_search_stop();
			}
		}
		if (found) {
			if (current_track != found) {
				track_segment = -3;
				track_step = -3;
			}
			current_track = found;
		}
	}
}

void actor_game_fielder_e::align_to_track()
{
	if (current_track && track_enabled)
		current_track->align_actor_to_track(this);
}

void actor_game_fielder_e::touch(colldesc_t *desc)
{
	actor_mover_e::touch(desc);
	if (desc->is_forward_contact)
		has_move_contact = true;
}

void actor_game_fielder_e::clip_delta(vec3_t *move)
{
	bool stopped = false;
	if (track_enabled && current_track) {
		vec3_t size = mass.dimensions;
		vec3_t delta, wanted;
		wanted = delta = *move;
		current_track->constrain_track_move(this, &delta);
		if (has_move_contact && (delta[0] != 0.0f || delta[2] != 0.0f)) {
			if (fabs(delta[0] - wanted[0]) > 0.0 || fabs(delta[2] - wanted[2]) > 0.0) {
				int i = 0;
				vec3_t pos = get_world_pos();
				pos[1] -= mass.dimensions_yred;
				if (mass.dimensions_yred > 0.0f && (type_user & 0x100))
					size[1] -= mass.dimensions_yred;
				vec3_t to, way;
				to = pos + delta;
				while (i++ < 5 && pos.length_squared() > 0.0001 && (pos - to).length_squared() > 0.0001) {
					colldesc_t *desc = phys_bound_test(server, pos, to, size, &mass.stop_matcher, &mass.stop_matcher);
					if (!desc)
						break;
					way = desc->local_pos - pos;
					way[1] = 0.0f;
					float length = way.length() - 0.05f;
					if (length > 0.05f) {
						way.normalize();
						way *= length;
					} else {
						way.reset();
						stopped = true;
					}
					vec3_t old;
					old = delta;
					if (delta[0] != wanted[0])
						delta[0] = way[0];
					if (delta[2] != wanted[2])
						delta[2] = way[2];
					if (old[0] == delta[0] && old[2] == delta[2])
						i = 6;
					current_track->constrain_track_move(this, &delta);
					to = pos + delta;
				}
				current_track->constrain_track_move(this, &delta);
				if (i >= 6 || stopped) {
					stop_motion();
					delta[0] = delta[2] = 0.0f;
				}
			}
			has_move_contact = false;
		}
		*move = delta;
	}
}

void actor_game_fielder_e::stop_motion()
{
	mass.position_velocity[0] = 0.0f;
	mass.position_velocity[1] = 0.0f;
	mass.position_velocity[2] = 0.0f;
}

void actor_game_fielder_e::get_firing_dir(vec3_t *dir)
{
	*dir = mass.c_rotation;
	ypr_2_cartes(dir, *dir);
}

void actor_game_fielder_e::get_firing_origin(vec3_t *origin)
{
	*origin = mass.r_position;
}

void actor_game_fielder_e::teleport_to(const vec3_t &position, const vec3_t &rotation)
{
	vec3_t velocity = mass.position_velocity;
	mass.r_position = position + vec3_t(0.0f, 0.01f, 0.0f);
	mass.c_rotation = rotation;
	velocity.negate();
	apply_acceleration(velocity);
	set_transforms_dirty();
	last_track_rotation = rotation;
	track_segment = -1;
	track_step = -1;
	previous_track = 0;
	camera_track = 0;
	current_track = 0;
	update_track();
	actor_camera_e *camera = game_module->find_actor_camera(server);
	if (camera && (camera->type & 2) && (camera->type_user & 0x200) && camera->tracked_actor == this)
		camera->restart_tracking(this);
}

void actor_game_fielder_e::get_camera_shot(camera_shot_t *shot)
{
	if (current_track)
		current_track->build_camera_shot(this, shot);
}

void actor_game_fielder_e::suspend_gameplay()
{
	saved_track_enabled = track_enabled;
	track_enabled = false;
	actor_mover_e::suspend_gameplay();
}

void actor_game_fielder_e::resume_gameplay()
{
	track_enabled = saved_track_enabled;
	actor_mover_e::resume_gameplay();
}

void actor_game_fielder_e::spawn_surface_dust(const vec3_t &pos, const vec3_t &dir, colldesc_t *desc)
{
	vec3_t origin, vector;
	game_material_t *material = 0;
	mass.axial.matrix.mult_point(&origin, pos);
	mass.axial.matrix.mult_vector(&vector, dir);
	vec3_t from, to, hit;
	from = origin;
	to = origin - vec3_t(0.0f, mass.dimensions[1], 0.0f);
	if (!desc) {
		if (phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.coll_matcher)) {
			vdatalist_t *history = phys_collide_history(server);
			if (history) {
				for (vdatalist_t::node_t *node = history->get_first(); node && !material; node = history->get_next(node)) {
					desc = (colldesc_t *)vdatalist_t::get_data(node);
					if (desc->entity && (desc->entity->type & 0x100))
						material = (game_material_t *)material_get_data(desc->material_idx);
				}
			}
		}
	} else if (desc->entity && (desc->entity->type & 0x100)) {
		material = (game_material_t *)material_get_data(desc->material_idx);
	}
	if (material) {
		object_e *dust = (object_e *)game_module->spawn_unsaved_script(server, material->dust_script.get_text(), 0);
		if (dust) {
			dust->mass.r_position = origin;
			cartes_2_ypr(&dust->mass.c_rotation, vector);
		}
	}
}

void actor_game_fielder_e::store_user_state(void *file)
{
	int version = 1;
	actor_mover_e::store_user_state(file);
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &track_enabled, sizeof(track_enabled));
	vfs_write(file, &shadow_width, sizeof(shadow_width));
	vfs_write(file, &shadow_alpha, sizeof(shadow_alpha));
	vfs_write(file, &is_view_active, sizeof(is_view_active));
	vfs_write(file, &last_track_origin, sizeof(last_track_origin));
}

void actor_game_fielder_e::restore_user_state(void *file)
{
	int version;
	actor_mover_e::restore_user_state(file);
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &track_enabled, sizeof(track_enabled));
	vfs_read(file, &shadow_width, sizeof(shadow_width));
	vfs_read(file, &shadow_alpha, sizeof(shadow_alpha));
	vfs_read(file, &is_view_active, sizeof(is_view_active));
	vfs_read(file, &last_track_origin, sizeof(last_track_origin));
}
