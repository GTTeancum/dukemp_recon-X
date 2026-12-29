// Names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_mduke_r_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"

const char *classname_actor_proj_mduke_r = "actor_proj_mduke_r";

actor_proj_mduke_r_e::actor_proj_mduke_r_e()
{
	type_user |= 0x400000;
	time_left = 10.0f;
	engine_sound = 0;
	homing_countdown = 1.0f;
	boost_countdown = 3.0f;
	model_scale[0] = 0.5f;
	model_scale[1] = 0.5f;
	model_scale[2] = 0.5f;
}

actor_proj_mduke_r_e::~actor_proj_mduke_r_e()
{
}

static const float mduke_r_turn_rate = 140.0f;	// name ours

void actor_proj_mduke_r_e::init()
{
	actor_proj_prpg_e::init();
	set_dimensions(vec3_t(20.0f, 20.0f, 20.0f));
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	engine_sound = snd_new("sounds/e08/weap/mduke_r_loop.ogg", 5, server);
}

void actor_proj_mduke_r_e::destroy()
{
	actor_proj_prpg_e::destroy();
	if (engine_sound) {
		snd_delete(engine_sound);
	}
	engine_sound = 0;
}

void actor_proj_mduke_r_e::take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (source != this && owner != this && !type)
		detonate_at(get_world_pos());
}

void actor_proj_mduke_r_e::c_handler()
{
	float dt = get_tdelta();
	actor_proj_prpg_e::c_handler();
	homing_countdown -= dt;
	boost_countdown -= dt;
	if (engine_sound) {
		snd_position(engine_sound, get_world_pos());
		if (!snd_playing(engine_sound))
			snd_play(engine_sound);
		if (boost_countdown <= 0.0f)
			snd_rate(engine_sound, 1.5f);
	}
	vec3_t target, velocity;
	vec3_t offset(0.0f, 0.0f, 0.0f);	// unused, removed by the compiler; the constructor counts for inlining
	if (game_module->get_local_player(server)) {
		target = game_module->get_local_player(server)->get_world_pos();
		target[1] -= game_module->get_local_player(server)->mass.dimensions[1] * 0.5f;
	}
	if (homing_countdown <= 0.0f && boost_countdown > 0.0f) {
		vec3_t dir = target - get_world_pos();
		steer_velocity(mass.position_velocity, dir, mduke_r_turn_rate, dt);
	}
	if (boost_countdown <= 0.0f) {
		velocity = mass.position_velocity;
		velocity.normalize();
		mass.position_velocity += velocity * 1500.0f * get_tdelta();
	}
	mass.c_rotation = mass.position_velocity;
	mass.c_rotation.normalize();
	cartes_2_ypr(&mass.c_rotation, mass.c_rotation);
	set_transforms_dirty();
}

// Turns a velocity toward a direction by at most rate degrees per second.
void actor_proj_mduke_r_e::steer_velocity(vec3_t &velocity, const vec3_t &direction, float rate, float dt)
{
	vec3_t turn(0.0f, 0.0f, 0.0f);
	vec3_t rotation;
	rate *= dt;
	cartes_2_ypr(&rotation, velocity);
	rotation.negate();
	vec3_t to;
	to = direction;
	to.rotate_delta(rotation);
	cartes_2_ypr(&to, to);
	wrap_yaw_pitch(to);
	if (to[0] < 0.0f)
		turn[0] = V_MAX(to[0], -rate);
	else
		turn[0] = V_MIN(to[0], rate);
	if (to[1] < 0.0f)
		turn[1] = V_MAX(to[1], -rate);
	else
		turn[1] = V_MIN(to[1], rate);
	velocity.rotate_delta(turn);
}

void actor_proj_mduke_r_e::draw(const vec3_t &camera)
{
	actor_proj_prpg_e::draw(camera);
	if (game_module->get_debug_level()) {
		matrix_t m;
		m.unify();
		m.translate(get_world_pos());
		rend_set_projection_type((projection_mode_t)1);
		rend_push_mult(&m, &m);
		rend_line_plain(0xffffff, vec3_t(0.0f, 0.0f, 0.0f), mass.position_velocity);
		rend_pop();
	}
}

void actor_proj_mduke_r_e::wrap_yaw_pitch(vec3_t &ypr)
{
	ypr[0] = (float)fmod(ypr[0], 360.0f);
	ypr[1] = (float)fmod(ypr[1], 360.0f);
	if (ypr[0] < 0.0f)
		ypr[0] += 360.0f;
	if (ypr[1] < 0.0f)
		ypr[1] += 360.0f;
	if (ypr[0] > 180.0f)
		ypr[0] -= 360.0f;
	if (ypr[1] > 180.0f)
		ypr[1] -= 360.0f;
}
