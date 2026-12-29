// Names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "game/game_types.h"
#include "p3/if_mm.h"
#include "p3/if_rend.h"
#include "game/gen/actor_proj_mduke_torp_e.h"
#include "p3/if_ci.h"
#include "p3/p3_collide.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_mduke_torp = "actor_proj_mduke_torp";

actor_proj_mduke_torp_e::actor_proj_mduke_torp_e()
{
	engine_sound = 0;
	torpedo_shader = 0;
	type_user |= 0x400000;
}

actor_proj_mduke_torp_e::~actor_proj_mduke_torp_e()
{
}

void actor_proj_mduke_torp_e::init()
{
	actor_projectile_e::init();
	set_dimensions(vec3_t(20.0f, 20.0f, 20.0f));
	mass.coll_matcher.reset_rules(false);
	mass.stop_matcher.reset_rules(false);
	mass.coll_matcher.accept_superset(2, 0x100, true);
	mass.stop_matcher.accept_superset(2, 0x100, true);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	engine_sound = snd_new("sounds/e08/weap/mduke_torp_loop.ogg", 5, server);
	torpedo_shader = mm_precache("models/e08/monst/mechnukem_torpedo.shd");
}

void actor_proj_mduke_torp_e::destroy()
{
	actor_projectile_e::destroy();
	if (engine_sound) {
		snd_delete(engine_sound);
	}
	engine_sound = 0;
	ci_dec_refs(torpedo_shader);
	torpedo_shader = 0;
}

void actor_proj_mduke_torp_e::c_handler()
{
	actor_projectile_e::c_handler();
	if (engine_sound) {
		snd_position(engine_sound, get_world_pos());
		if (!snd_playing(engine_sound))
			snd_play(engine_sound);
	}
	vec3_t target;
	if (game_module->get_local_player(server)) {
		target = game_module->get_local_player(server)->get_world_pos();
		target[1] -= game_module->get_local_player(server)->mass.dimensions[1] * 0.5f;
	}
	mass.position_velocity = target - get_world_pos();
	mass.position_velocity.normalize();
	mass.position_velocity *= 300.0f;
	set_transforms_dirty();
}

void actor_proj_mduke_torp_e::touch(colldesc_t *c)
{
	actor_projectile_e::touch(c);
	if (c->entity->type & 2)
		((actor_base_e *)c->entity)->take_damage(7, damage, mass.position_velocity, this, this);
	if (!replicated)
		srv_kill(server, this);
}

void actor_proj_mduke_torp_e::draw(const vec3_t &camera)
{
	vec3_t origin(0.0f, 0.0f, 0.0f);
	actor_model_e::draw(camera);
	sprite_t sprite;
	sprite.pos = get_world_pos();
	sprite.size = 1.0f;
	sprite.color = 0xffffffff;
	sprite.uv0[0] = 0.0f;
	sprite.uv0[1] = 0.0f;
	sprite.uv1[0] = 1.0f;
	sprite.uv1[1] = 1.0f;
	rend_sprite(torpedo_shader, origin, 255.0f, 1, &sprite, 1.0f, 1.0f, false, -1.0f);
	if (game_module->get_debug_level()) {
		rend_set_projection_type((projection_mode_t)1);
		matrix_t m;
		m.unify();
		m.translate(get_world_pos());
		rend_push_mult(&m, &m);
		rend_line_plain(0xffffff, vec3_t(0.0f, 0.0f, 0.0f), mass.position_velocity);
		rend_pop();
	}
}
