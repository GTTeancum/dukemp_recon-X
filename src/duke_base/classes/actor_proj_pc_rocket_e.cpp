// Names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_pc_rocket_e.h"
#include "game/gen/actor_projectile_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/boss_porkchopper_e.h"
#include "game/gen/jet_exhaust_e.h"
#include "game/api.h"
#include "p3/p3_defs.h"
#include "p3/p3_collide.h"
#include <stdlib.h>
#include <string.h>
#include "game/gen/game_module_t.h"
#include "game/point_dist.h"
#include "pmd/engine_inline.h"

const char *classname_actor_proj_pc_rocket = "actor_proj_pc_rocket";

actor_proj_pc_rocket_e::actor_proj_pc_rocket_e()
{
	engine_sound = 0;
	exhaust = 0;
	chopper = 0;
	gravity_disabled = true;
}

actor_proj_pc_rocket_e::~actor_proj_pc_rocket_e()
{
}

void actor_proj_pc_rocket_e::init()
{
	actor_projectile_e::init();
	hit = false;
	falling = false;
	explode_time = 0.0;
	death_time = 0.0;
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	engine_sound = snd_new("sounds/e01/monst/chopper-fire-rocket.ogg", 5, server);
	snd_distances(engine_sound, 300.0f, 1000.0f);
	for (entity_base_t *child = child_list; child; child = child->next_in_context) {
		if (stricmp(child->name, "jet_exhaust") == 0) {
			exhaust = (jet_exhaust_e *)child;
			break;
		}
	}
}

void actor_proj_pc_rocket_e::destroy()
{
	actor_projectile_e::destroy();
	if (engine_sound) {
		snd_delete(engine_sound);
		engine_sound = 0;
	}
}

// The linker folded this copy with actor_proj_homing_grenade_e::draw (0x4f980).
void actor_proj_pc_rocket_e::draw(const vec3_t &camera)
{
	actor_projectile_e::draw(camera);
	if (game_module->get_debug_level()) {
		matrix_t m;
		vec3_t rotation;
		vec3_t last;
		vec3_t point;
		int i, j;

		m.unify();
		m.translate(mass.r_position);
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
}

void actor_proj_pc_rocket_e::c_handler()
{
	actor_projectile_e::c_handler();
	if (hit == true && explode_time == 0.0) {
		detonate();
		return;
	}
	if (engine_sound) {
		snd_position(engine_sound, get_world_pos());
		if (!snd_playing(engine_sound))
			snd_play(engine_sound);
	}
	if (falling)
		update_rocket_arc();
	if (explode_time != 0.0 && server->loc_time - explode_time > 2.0 && !replicated)
		srv_kill(server, this);
	if (death_time != 0.0 && server->loc_time > death_time)
		srv_kill(server, this);
}

void actor_proj_pc_rocket_e::update_rocket_arc()
{
	if (!hidden) {
		if (launch_position.dist_squared(get_world_pos()) >= rise_distance_squared) {
			hidden = true;
			draw_enabled = false;
			mass.physics = 0;
			if (exhaust)
				exhaust->active.send(sid, uid, 0);
		}
	} else if (server->loc_time > fall_time) {
		vec3_t velocity(0.0f, -fall_speed, 0.0f);
		falling = false;
		hidden = false;
		draw_enabled = true;
		mass.physics = 1;
		mass.r_position = fall_start;
		mass.position_velocity.set(0.0f, 0.0f, 0.0f);
		apply_acceleration(velocity);
		cartes_2_ypr(&mass.c_rotation, velocity);
		set_transforms_dirty();
		if (exhaust) {
			exhaust->first = true;
			exhaust->active.send(sid, uid, 1);
		}
		death_time = server->loc_time + 10.0;
	}
}

// The rocket will fall on the target once it has risen and waited; it notes how far from here the start of the fall lies.
void actor_proj_pc_rocket_e::schedule_descent(vec3_t start, vec3_t target, float time, float speed)
{
	hidden = false;
	fall_time = time;
	fall_start = target;
	launch_position = mass.r_position;
	float distance = point_dist_squared(launch_position, start);
	rise_distance_squared = distance;
	fall_speed = speed;
	falling = true;
}

void actor_proj_pc_rocket_e::touch(colldesc_t *c)
{
	actor_projectile_e::touch(c);
	if (c->is_forward_contact)
		hit = true;
}

void actor_proj_pc_rocket_e::physics()
{
	actor_mover_e::physics();
	apply_ignored_contacts(&mass.coll_matcher);
	apply_ignored_contacts(&mass.stop_matcher);
}

void actor_proj_pc_rocket_e::detonate()
{
	if (pending_signal)
		return;
	apply_blast_damage(damage_radius, damage, 0);
	entity_t *entity = game_module->spawn_unsaved_entity(server, classname_actor_explo, 0);
	if (entity) {
		actor_explo_e *explo = (actor_explo_e *)entity;
		explo->set_explosion_type("Effect 1");
		explo->init();
		explo->mass.r_position = mass.r_position;
	}
	explode_time = get_time();
	draw_enabled = false;
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	if (exhaust)
		exhaust->active.send(sid, uid, 0);
	if (last && (rand() & 7) == 7 && chopper)
		chopper->drop_ammo(get_world_pos(), 0.0f, false);
}
