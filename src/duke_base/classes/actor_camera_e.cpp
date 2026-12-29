// Names: see the header.
#include <math.h>
#include <stdlib.h>
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_asm.h"
#include "p3/p3_defs.h"
#include "game/game_types.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_camera_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include "game/game_process.h"
#include "plugins/p3_inl.h"

const char *classname_actor_camera = "actor_camera";

// The console variables of the camera with their values, updated once per frame. Names ours except those of the variables.
enum camera_var_id_t {
	CAM_VSPRING, CAM_VDAMP, CAM_HSPRING, CAM_HDAMP, CAM_RSPRING, CAM_RDAMP, CAM_SPEED, CAM_ACCEL_F, CAM_ACCEL_F_2, CAM_TRANS,
	CAM_FLY_SPEED, CAM_FLY_SPIN, CAM_NEAR, CAM_FAR, CAM_FOV, CAM_VARS
};

struct camera_var_t {	// size 0xc
	cvar_t *var;	// 0x0
	float value;	// 0x4
	const char *name;	// 0x8
};

static camera_var_t camera_vars[CAM_VARS] = {
	{ 0, -1.0f, "g_cam_vspring" },
	{ 0, -1.0f, "g_cam_vdamp" },
	{ 0, -1.0f, "g_cam_hspring" },
	{ 0, -1.0f, "g_cam_hdamp" },
	{ 0, -1.0f, "g_cam_rspring" },
	{ 0, -1.0f, "g_cam_rdamp" },
	{ 0, -1.0f, "g_cam_speed" },
	{ 0, -1.0f, "g_cam_accel_f" },
	{ 0, -1.0f, "g_cam_accel_f" },
	{ 0, -1.0f, "g_cam_trans" },
	{ 0, -1.0f, "g_cam_fly_speed" },
	{ 0, -1.0f, "g_cam_fly_spin" },
	{ 0, -1.0f, "g_cam_near" },
	{ 0, -1.0f, "g_cam_far" },
	{ 0, -1.0f, "g_cam_fov" }
};

actor_camera_e::actor_camera_e()
{
	type_user |= 0x200;
	storeable_state = 0;
	shaders_warmed_up = false;
	transition_shots.init_mm(16, &transition_node_pool);
	reset_camera_state();
}

actor_camera_e::~actor_camera_e()
{
	while (transition_shots.get_count())
		mem_sys_free(transition_shots.remove_first());
}

void actor_camera_e::reset_camera_state()
{
	field_b7c.set(0.0f, 0.0f, 0.0f);
	field_b88.set(0.0f, 0.0f, 0.0f);
	field_b64.set(0.0f, 0.0f, 0.0f);
	field_b70.set(0.0f, 0.0f, 0.0f);
	previous_shot.clear();
	current_shot.clear();
	field_b24 = 0.0f;
	field_b28 = 0;
	tracked_actor = 0;
	previous_target = 0;
	while (transition_shots.get_count())
		mem_sys_free(transition_shots.remove_first());
	tracking_frames = 0;
}

void actor_camera_e::init()
{
	reset_camera_state();
	object_e::init();
}

void actor_camera_e::move_to_server(entity_proc_t *new_server)
{
	actor_base_e::move_to_server(new_server);
	vptrlist_t::node_t *prev;
	for (vptrlist_t::node_t *node = transition_shots.get_last(); node; node = prev) {
		camera_shot_t *shot = (camera_shot_t *)transition_shots.get_ptr(node);
		prev = transition_shots.get_prev(node);
		transition_shots.remove_pos(node);
		mem_sys_free(shot);
	}
	reset_camera_state();
}

void actor_camera_e::refresh_camera_cvars()
{
	int i;
	for (i = 0; i < CAM_VARS; i++) {
		if (!camera_vars[i].var)
			camera_vars[i].var = cvar_get(camera_vars[i].name);
	}
	for (i = 0; i < CAM_VARS; i++) {
		if (camera_vars[i].var && (camera_vars[i].var->changed || camera_vars[i].value <= -1.0f)) {
			camera_vars[i].value = (float)atof(camera_vars[i].var->value);
			camera_vars[i].var->changed = false;
		}
	}
}

void actor_camera_e::build_camera_matrices(matrix_t *matrix, matrix_t *inverse)
{
	axial_t axial;
	vec3_t pos(0.0f, 0.0f, 0.0f);
	vec3_t rot(0.0f, 0.0f, 0.0f);
	vec3_t shake(0.0f, 0.0f, 0.0f);
	tmatcher_t match;	// not used; its constructor and destructor are in the original
	map_settings_e *settings = game_module->get_map_settings(server);
	axial.unify();
	update_transforms();
	float near_clip, far_clip, fov;
	rend_projection_get(&near_clip, &far_clip, &fov);
	if (camera_vars[CAM_NEAR].value != near_clip || camera_vars[CAM_FAR].value != far_clip || camera_vars[CAM_FOV].value != fov)
		rend_projection_change(camera_vars[CAM_NEAR].value, camera_vars[CAM_FAR].value, camera_vars[CAM_FOV].value);
	if (settings) {
		int clip = settings->far_clip;
		if (clip != -1)
			rend_projection_change(camera_vars[CAM_NEAR].value, (float)clip, camera_vars[CAM_FOV].value);
	}
	game_module->get_camera_shake(server, &pos, &rot, &shake);
	vec3_t origin;
	origin = pos + get_world_pos();
	axial.translate(origin);
	axial.rotate(vec3_t(0.0f, field_b24 * 5.0f, 0.0f));
	axial.rotate(rot + mass.c_rotation);
	axial.rotate(shake);
	*matrix = axial.matrix;
	*inverse = axial.inverse;
}

void actor_camera_e::process_input(int input)
{
	if (input >= 0) {
		game_base_proc_t *game = game_module->game;
		float dt = sys_get_timedelta(&game->timer);
		vec3_t delta(0.0f, 0.0f, 0.0f);
		delta[0] += inp_impulse_value(0x66, input);
		delta[0] -= inp_impulse_value(0x65, input);
		delta[1] += inp_impulse_value(0x6f, input);
		delta[1] -= inp_impulse_value(0x70, input);
		delta[2] += inp_impulse_value(0x67, input);
		delta[2] -= inp_impulse_value(0x68, input);
		delta *= camera_vars[CAM_FLY_SPEED].value * dt;
		mass.axial.matrix.mult_vector(&delta);
		mass.r_position += delta;
		vec3_t turn(inp_impulse_value(0xcc, input) - inp_impulse_value(0xcb, input), inp_impulse_value(0xc9, input) - inp_impulse_value(0xca, input), 0.0f);
		mass.c_rotation += turn;
		set_transforms_dirty();
	}
}

void actor_camera_e::suspend_gameplay()
{
	actor_base_e::suspend_gameplay();
}

void actor_camera_e::resume_gameplay()
{
	actor_base_e::resume_gameplay();
	restart_tracking(tracked_actor);
}

void actor_camera_e::c_handler()
{
	float dt = (float)server->loc_tdelta;
	actor_base_e::c_handler();
	refresh_camera_cvars();
	if (!is_suspended && tracked_actor && tracked_actor != this) {
		camera_shot_t shot;
		shot = current_shot;
		shot.snap_to_shot = false;
		tracked_actor->get_camera_shot(&shot);
		if (shot.blend_previous_shot && previous_target) {
			current_shot.duration = shot.duration;
			queue_camera_transition(&current_shot);
		}
		current_shot = shot;
		current_shot.blend_previous_shot = false;
		current_shot.skip_camera_collision = false;
		if (current_shot.snap_to_shot)
			previous_target = 0;
		if (current_shot.position.length_squared() > 0.001f && previous_shot.position.length_squared() > 0.001f) {
			current_shot.impulse = current_shot.position - previous_shot.position;
			current_shot.impulse /= dt;
		}
		if (current_shot.rotation.length_squared() > 0.001f && previous_shot.rotation.length_squared() > 0.001f) {
			current_shot.rotation_impulse = current_shot.rotation - previous_shot.rotation;
			current_shot.rotation_impulse /= dt;
		}
		blend_camera_transitions();
		update_camera_position();
		update_camera_rotation();
	}
	previous_shot = current_shot;
	previous_target = tracked_actor;
	set_transforms_dirty();
}

void actor_camera_e::queue_camera_transition(camera_shot_t *new_shot)
{
	camera_shot_t *last = 0;
	if (transition_shots.get_first())
		last = (camera_shot_t *)transition_shots.get_ptr(transition_shots.get_first());
	camera_shot_t *shot = (camera_shot_t *)mem_sys_alloc(sizeof(camera_shot_t));
	memset(shot, 0, sizeof(camera_shot_t));
	if (transition_shots.get_count() == 0)
		transition_shots.append(shot);
	else
		transition_shots.insert(transition_shots.get_first(), shot);
	memcpy(shot, new_shot, sizeof(camera_shot_t));
	shot->start = (float)server->loc_time;
	if (last) {
		shot->impulse += last->velocity;
		shot->rotation_impulse += last->rotation_velocity;
	}
}

void actor_camera_e::restart_tracking(actor_base_e *target)
{
	reset_camera_state();
	set_camera_target(target);
}

// Impulse after dt; stops at zero. Name ours.
#define SLOW_DOWN(v, a, b) \
	a = v; \
	a.negate(); \
	a.normalize(); \
	b = v + a * friction * dt; \
	if ((b - v).length() > v.length()) \
		v.reset(); \
	else \
		v = b;

// Runs the queued camera moves: every move blends from the one before it.
void actor_camera_e::blend_camera_transitions()
{
	float dt = (float)server->loc_tdelta;
	float now = (float)server->loc_time;
	float friction = camera_vars[CAM_SPEED].value;
	vptrlist_t::node_t *pos = transition_shots.get_last();
	while (pos) {
		camera_shot_t *shot = (camera_shot_t *)transition_shots.get_ptr(pos);
		if (now - shot->start > shot->duration) {
			vptrlist_t::node_t *prev = transition_shots.get_prev(pos);
			transition_shots.remove_pos(pos);
			mem_sys_free(shot);
			pos = prev;
		} else
			pos = transition_shots.get_prev(pos);
	}
	camera_shot_t *shot = 0;
	for (pos = transition_shots.get_first(); pos; pos = transition_shots.get_next(pos)) {
		camera_shot_t *last = shot;
		shot = (camera_shot_t *)transition_shots.get_ptr(pos);
		double elapsed = now - shot->start;
		double t = 1.0;
		if (elapsed <= shot->duration)
			t = 1.0 - (cos(elapsed / shot->duration * 3.14159265f) + 1.0) * 0.5;
		vec3_t v[3];
		SLOW_DOWN(shot->impulse, v[0], v[1])
		SLOW_DOWN(shot->rotation_impulse, v[0], v[1])
		v[0] = shot->rotation;
		v[1] = shot->position;
		if (!last) {
			v[0].lerp(shot->rotation, current_shot.rotation, (float)t);
			v[1].lerp(shot->position, current_shot.position, (float)t);
		} else {
			v[0].lerp(shot->rotation, last->rotation, (float)t);
			v[1].lerp(shot->position, last->position, (float)t);
		}
		v[0] += shot->rotation_impulse * dt;
		v[1] += shot->impulse * dt;
		shot->rotation_velocity = (v[0] - shot->rotation) / dt;
		shot->velocity = (v[1] - shot->position) / dt;
		shot->rotation = v[0];
		shot->position = v[1];
	}
	pos = transition_shots.get_last();
	if (pos)
		current_shot = *(camera_shot_t *)transition_shots.get_ptr(pos);
}

void actor_camera_e::update_camera_position()
{
	float dt = (float)server->loc_tdelta;
	if (tracking_frames <= 3)
		tracking_frames++;
	if (tracked_actor != previous_target) {
		field_b7c.set(0.0f, 0.0f, 0.0f);
		mass.r_position = current_shot.position;
		return;
	}
	float min_v = current_shot.vertical_slack + 0.001f;
	float min_h = current_shot.horizontal_slack + 0.001f;
	vec3_t vert = mass.r_position;
	vec3_t horz = mass.r_position;
	game_module->apply_camera_spring(&horz, mass.r_position, current_shot.position, previous_shot.position, camera_vars[CAM_HSPRING].value, camera_vars[CAM_HDAMP].value, min_h, dt);
	game_module->apply_camera_spring(&vert, mass.r_position, current_shot.position, previous_shot.position, camera_vars[CAM_VSPRING].value, camera_vars[CAM_VDAMP].value, min_v, dt);
	mass.r_position[0] = horz[0];
	mass.r_position[2] = horz[2];
	mass.r_position[1] = vert[1];
}

// Two forms of the conversions, existence inferred: the inline sites that the budget of 0x8d3b0 needs. Names ours.
inline void to_cartes(vec3_t *r, const vec3_t &v) { ypr_2_cartes(r, v); }

inline void to_ypr(vec3_t *r, const vec3_t &v) { cartes_2_ypr(r, v); }

void actor_camera_e::update_camera_rotation()
{
	vec3_t dir;
	float dt = (float)server->loc_tdelta;
	if (tracked_actor != previous_target) {
		field_b88.reset();
		dir = current_shot.rotation - mass.r_position;
		dir.normalize();
		if (dir.length_squared() < 0.0001f)
			mass.c_rotation.reset();
		else
			to_ypr(&mass.c_rotation, dir);
		return;
	}
	vec3_t target;
	target = current_shot.rotation - current_shot.position;
	vec3_normalize(&target);
	vec3_t old_dir;
	old_dir = previous_shot.rotation - previous_shot.position;
	old_dir.normalize();
	to_cartes(&mass.c_rotation, mass.c_rotation);
	game_module->apply_camera_spring(&mass.c_rotation, mass.c_rotation, target, old_dir, camera_vars[CAM_RSPRING].value, camera_vars[CAM_RDAMP].value, 0.001f, dt);
	to_ypr(&mass.c_rotation, mass.c_rotation);
}

actor_base_e *actor_camera_e::set_camera_target(actor_base_e *target)
{
	actor_base_e *previous = tracked_actor;
	clear_camera_target(previous);
	tracked_actor = target;
	return previous;
}

void actor_camera_e::clear_camera_target(actor_base_e *target)
{
	if (tracked_actor == target) {
		tracked_actor = 0;
	}
}

void actor_camera_e::draw(const vec3_t &camera)
{
	if (!shaders_warmed_up) {
		const char *shaders[] = {
			"shaders/effects/pbe.shd",
			"shaders/effects/flame.shd",
			"shaders/effects/fire.shd",
			"shaders/particles/explo.shd",
			"shaders/effects/arrow.shd",
			"shaders/effects/arrow_ground.shd",
			0
		};
		const char **name = shaders;
		sprite_t sprite;
		sprite.color = 0xffffffff;
		sprite.size = 1.0f;
		sprite.rotation = 0.0f;
		sprite.uv0.set(0.0f, 0.0f);
		sprite.uv1.set(1.0f, 1.0f);
		rend_camera_inverse()->mult_point(&sprite.pos, vec3_t(0.0f, 0.0f, -100.0f));
		for (; *name; name++) {
			c_item_t *shader = mm_precache(*name);
			if (shader) {
				rend_sprite(shader, vec3_t(0.0f, 0.0f, 0.0f), 255.0f, 1, &sprite, 0.0001f, 0.0001f, false, -1.0f);
				ci_dec_refs(shader);
			}
		}
		shaders_warmed_up = true;
	}
}
