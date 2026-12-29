

// Names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/pack_color.h"
#include "game/gen/monst_fly_e.h"
#include "game/gen/monst_base_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <stdlib.h>
#include "p3/if_rend.h"
#include "game/gen/game_track_base_e.h"
#include "game/ai_server.h"

const char *classname_monst_fly = "monst_fly";

monst_anim_set_t monst_fly_e::anims;

static int def_morph_target_level = 1;

evalue_def_t monst_fly_e::evd_morph_target_level = { monst_base_e::last_evalue_def(), "morph_target_level", 0, &def_morph_target_level, ET_INT, 0x0, sizeof(int), -1, offsetof(monst_fly_e, morph_target_level), -1, -1, 0, ME_INT, 0 };

void monst_fly_e::take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	monst_base_e::take_damage(type, damage, direction, source, owner);
}

monst_fly_e::monst_fly_e()
{
	alarmed = false;
	alarm_time = 0.0f;
	field_bdc = 2;
	monst_type = 4;
	type_user |= 0x40;
	flags.can_morph = true;
	morph_target_level = def_morph_target_level;
}

monst_fly_e::~monst_fly_e()
{
}

void monst_fly_e::init()
{
	monst_base_e::init();
	flags.shrunk = true;
	eye_height = 0.0f;
	shadow_width = 0.0f;
	state_change_time = 3.0f;
	brightness = 1.0f;
	sound = snd_new("sounds/e04/monst/fly.ogg", 5, server);
	shader = mm_precache("shaders/particles/fly.shd");
	morph->target_level = morph_target_level;
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_ptr(this);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x80, false);
	mass.stop_matcher.deny_superset(2, 0x20, false);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.accept_superset(2, 0x40, true);
	mass.coll_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x80, false);
	mass.coll_matcher.deny_superset(2, 0x100, false);
}

void monst_fly_e::destroy()
{
	monst_base_e::destroy();
	if (sound) {
		snd_delete(sound);
		sound = 0;
	}
	if (shader) {
		ci_dec_refs(shader);
		shader = 0;
	}
}

void monst_fly_e::c_handler()
{
	if (is_suspended) {
		actor_game_fielder_e::c_handler();
		return;
	}
	monst_base_e::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (flags.dead) {
		if (sound && snd_playing(sound)) {
			snd_position(sound, mass.r_position);
			if (on_ground) {
				snd_stop(sound);
			} else {
				float rate = 1.0f - ((float)get_time() - alarm_time) * 0.45f;
				snd_rate(sound, __max(0.85f, rate));
			}
		}
	} else if (sound) {
		snd_position(sound, mass.r_position);
		if (!snd_playing(sound))
			snd_play(sound);
	}
}

void monst_fly_e::handle_death(bool gib, bool in_front, int chance, int type)
{
	flags.gibbed = true;
	monst_base_e::handle_death(gib, in_front, chance, type);
	mass.coll_matcher.deny_superset(2, 0, false);
	mass.stop_matcher.deny_superset(2, 0, false);
	alarm_time = server->loc_time;
}

vec3_t monst_fly_e::choose_patrol_point(int index)
{
	vec3_t position = mass.r_position;
	if ((float)get_time() > alarm_time || flags.dead) {
		move_speed = 1.0f;
		alarmed = false;
	}
	if (!alarmed) {
		object_e *target = game_module->get_ai_server(server)->nearest_target(this);
		if (target && target->get_world_pos().dist_squared(mass.r_position) < 1000.0f * 1000.0f) {
			position = target->get_world_pos();
		} else {
			float sign = (rand() & 1) ? 1.0f : -1.0f;
			position[0] = position[2] = (rand() & 31) * sign + home[0];
			position[1] = 5 - (rand() & 31) + home[1];
		}
	} else {
		float sign = (rand() & 1) ? 1.0f : -1.0f;
		position[0] = position[2] = (rand() & 31) * sign + alert_position[0];
		position[1] = 5 - (rand() & 31) + alert_position[1];
	}
	if (track_enabled)
		current_track->project_point_to_track(&position);
	return position;
}

void monst_fly_e::update_ai_state()
{
	if (state < 20) {
		set_alert_time(0.0f, false);
		update_passive_ai();
		if (anim != 14 && anim != 13 && state != 13 && state != 12) {
			handle_obstacle_ahead();
		} else {
			next_state_time = server->loc_time;
		}
	}
}

void monst_fly_e::receive_alert(const monst_alert_t *alert)
{
	if (flags.dead == true)
		return;
	if (alert->kind != 3) {
		monst_base_e::receive_alert(alert);
		return;
	}
	alert_position = alert->position;
	alert->monster->flags.bit_4 = true;
	alarmed = true;
	alarm_time = (float)server->loc_time + 25.0f;
	next_state_time = (float)server->loc_time;
	flags.arrived = true;
	move_speed = 2.5f;
}

bool monst_fly_e::can_react_to_player_contact()
{
	return false;
}

bool monst_fly_e::is_ground_missing_ahead()
{
	return false;
}

void monst_fly_e::gib_body(bool gib)
{
	if (!flags.gibbed && death_type != 3) {
		if (!gib && health > -30.0f)
			return;
		flags.gibbed = true;
		mass.physics = 0;
	}
}

void monst_fly_e::store_user_state(void *file)
{
	int version;
	vfs_write(file, &version, 4);
	vfs_write(file, &alarmed, 1);
	float time = alarm_time - (float)get_time();
	vfs_write(file, &time, 4);
	vfs_write(file, &alert_position, 12);
	vfs_write(file, &brightness, 4);
	monst_flying_e::store_user_state(file);
}

void monst_fly_e::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &alarmed, 1);
	vfs_read(file, &alarm_time, 4);
	vfs_read(file, &brightness, 4);
	monst_flying_e::restore_user_state(file);
}

void monst_fly_e::finish_restore()
{
	alarm_time += get_time();
	monst_base_e::finish_restore();
}

void monst_fly_e::draw(const vec3_t &camera)
{
	monst_base_e::draw(camera);
	draw_sprite();
}

void monst_fly_e::draw_sprite()
{
	if (shader) {
		sprite_t sprite;
		sprite.pos.set(0.0f, 0.0f, 0.0f);
		sprite.color = (int)brightness;
		sprite.color = PACK_COLOR(sprite.color, sprite.color, sprite.color, sprite.color);
		sprite.size = 2.0f;
		sprite.rotation = 0.0f;
		sprite.uv0.set(0.0f, 0.0f);
		sprite.uv1.set(1.0f, 1.0f);
		matrix_t m;
		m.unify();
		m.translate(get_world_pos());
		rend_push_mult(&m, &m);
		rend_sprite(shader, vec3_t(0.0f, 0.0f, 0.0f), 255.0f, 1, &sprite, 0.2f, 0.2f, 0, -1.0f);
		rend_pop();
	}
}

void monst_fly_e::set_alpha(float alpha)
{
	brightness = __max(0.0f, __min(255.0f, alpha * 255.0f));
}
