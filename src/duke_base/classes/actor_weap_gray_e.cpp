// Names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_gray_e.h"
#include "game/gen/free_light_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#pragma hdrstop
#include "game/gen/actor_weap_gray_e.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_gray = "actor_weap_gray";

actor_weap_gray_e::actor_weap_gray_e()
{
	last_variant = -1;
	beam = 0;
	attack_sound = 0;
	attack_anim = 0;
	up_attack_anim = 1;
	ladder_left_attack_anim = 2;
	ladder_left_idle_anim = 3;
	ladder_attack_anim = 4;
	ladder_idle_anim = 5;
	ladder_back_attack_anim = 6;
	ladder_back_idle_anim = 7;
	swing_attack_anim = 8;
	crouch_attack_anim = 9;
	idle_kind = -1;
	ammo_time = 0.0f;
	attack_update_pending = false;
	beam_light = 0;
	allow_muzzle_drips = true;
	next_shake = 0.0f;
}

actor_weap_gray_e::~actor_weap_gray_e()
{
}

void actor_weap_gray_e::destroy()
{
	actor_weap_muzzle_light_e::destroy();
	weapon_anims.release();
	if (attack_sound)
		snd_delete(attack_sound);
	if (start_sound)
		snd_delete(start_sound);
	if (end_sound)
		snd_delete(end_sound);
}

void actor_weap_gray_e::read_weapon_property(const char *key, def_obj_t *def)
{
	actor_weap_muzzle_light_e::read_weapon_property(key, def);
	if (strcmp("idle_delay", key) == 0) {
		idle_delay = def->get_real(key, -1);
	} else if (strcmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	} else if (strcmp("proj_ammo_rate", key) == 0) {
		ammo_rate = def->get_real(key, -1);
	} else if (strcmp("anim_class", key) == 0) {
		switch (def->get_int(key, -1)) {
		case 0:
			anim_class = "single";
			break;
		case 1:
			anim_class = "heavy";
			break;
		case 2:
			anim_class = "throw";
			break;
		}
	}
}

void actor_weap_gray_e::init()
{
	entity_base_t *child;

	actor_weap_muzzle_light_e::init();
	weapon_anims.add_ref();
	load_weapon_anims(&weapon_anims, "gray_anims");
	for (child = child_list; child; child = child->next_in_context) {
		if (child->type & 2 && child->type_user & 0x400 && strcmpi(child->get_classname(), "actor_proj_gray") == 0) {
			beam = (actor_proj_gray_e *)child;
			beam->weapon = this;
			break;
		}
	}
	for (child = child_list; child; child = child->next_in_context) {
		if (child->type & 0x40 && stricmp(child->name, "gray_light") == 0) {
			beam_light = (free_light_e *)child;
			beam_light->activate.send(sid, uid, 0);
		}
	}
	load_weapon_properties("gray_desc");
	if (snd_new) {
		attack_sound = snd_new("sounds/e03/weap/gr_attack.ogg", 4, (entity_proc_t *)-1);
		start_sound = snd_new("sounds/e03/weap/gr_start.ogg", 1, (entity_proc_t *)-1);
		end_sound = snd_new("sounds/e03/weap/gr_end.ogg", 1, (entity_proc_t *)-1);
	}
	if (model_inst) {
		for (int i = 0; i < skmod_get_part_count(model_inst); i++) {
			if (stricmp(skmod_get_part_name(model_inst, i), "gray_goo_fx") == 0)
				skmod_set_shader_by_name(model_inst, "models/e03/weap/gray_goo_fx.shd", i);
			else if (stricmp(skmod_get_part_name(model_inst, i), "gray_glass") == 0)
				skmod_set_shader_by_name(model_inst, "models/e03/weap/gray_glass.shd", i);
		}
	}
}

void actor_weap_gray_e::c_handler()
{
	actor_weap_muzzle_light_e::c_handler();
	update_unholster();
	update_holster();
	update_beam_release();
	update_ladder_idle();
	update_muzzle_drips();
	if (!(command & 2)) {
		end_pending = true;
	}
	attack_update_pending = true;
	if (state == 6) {
		draw_enabled = true;
	}
}

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_gray_e::update_holster()
{
	if (state != WPS_IDLE && state != WPS_ATTACKING) {
		if (state == WPS_HOLSTERING && anim_done == true) {
			state = WPS_NONE;
			status &= ~WPF_DRAWN;
		}
	} else if (!(command & WPF_DRAWN)) {
		if (play_weapon_anim(WPS_HOLSTERING)) {
			state = WPS_HOLSTERING;
		}
	}
}

void actor_weap_gray_e::pre_draw()
{
	entity_t::pre_draw();
	if (attack_update_pending) {
		update_attack();
	}
}

void actor_weap_gray_e::update_ladder_idle()
{
	if (pose.ladder == true) {
		int variant;
		int kind;
		if (pose.ladder_back == true) {
			variant = ladder_back_idle_anim;
			kind = 2;
		} else if (pose.ladder_left == true) {
			variant = ladder_left_idle_anim;
			kind = 0;
		} else {
			variant = ladder_idle_anim;
			kind = 1;
		}
		if (state == WPS_IDLE) {
			if (idle_kind >= 0 && idle_kind <= 2) {
				if (kind == idle_kind) {
					if (anim_done == true)
						pause_weapon_anim();
				} else {
					play_weapon_anim(WPS_ATTACKING, variant);
				}
			} else {
				play_weapon_anim(WPS_ATTACKING, variant);
			}
			idle_kind = kind;
		}
	} else if (idle_kind >= 0) {
		idle_kind = -1;
		fade_weapon_anim(0.1f, true);
	}
}

void actor_weap_gray_e::update_beam_release()
{
	if (beam) {
		if ((command & WPF_FIRE) != WPF_FIRE && beam->active) {
			beam->set_beam_active(false);
			if (beam_light)
				beam_light->activate.send(sid, uid, 0);
			if (end_sound) {
				snd_position(end_sound, get_world_pos());
				snd_play(end_sound);
			}
			if (attack_sound && snd_playing(attack_sound) && !snd_paused(attack_sound))
				snd_pause(attack_sound);
		} else {
			beam->set_shooter(get_wielder());
		}
	}
}

// Every weapon has its own copy; the linker folded them to one (0x56160).
void actor_weap_gray_e::update_unholster()
{
	if (!state) {
		if (WPF_DRAWN & command) {
			if (play_weapon_anim(WPS_UNHOLSTERING)) {
				draw_enabled = true;
				state = WPS_UNHOLSTERING;
				status |= WPF_DRAWN;
			}
		}
	} else if (state == WPS_UNHOLSTERING && anim_done == true) {
		state = WPS_IDLE;
	}
}

void actor_weap_gray_e::update_attack()
{
	float time = server->loc_time;

	attack_update_pending = false;
	if (!(command & WPF_FIRE))
		last_variant = -1;
	float delta = now - last_shot;
	if (end_sound)
		snd_position(end_sound, get_world_pos());
	if (command & WPF_FIRE && owner && owner->type & 2 && owner->type_user & 0x10) {
		actor_game_fielder_e *user = (actor_game_fielder_e *)owner;
		if (!user->get_ammo_count(weapon_ammo[weapon])) {
			last_shot = now;
			if (beam)
				beam->set_beam_active(false);
			if (beam_light)
				beam_light->activate.send(sid, uid, 0);
			if (attack_sound && snd_playing(attack_sound) && !snd_paused(attack_sound))
				snd_pause(attack_sound);
			if (end_sound && end_pending) {
				end_pending = false;
				snd_position(end_sound, get_world_pos());
				snd_play(end_sound);
			}
			ammo_time = 0.0f;
			request_weapon_switch();
			command &= ~WPF_FIRE;
		}
		ammo_time += (float)server->loc_tdelta;
		if ((int)(ammo_time * ammo_rate) > 0) {
			user->consume_ammo(weapon_ammo[weapon], user->get_ammo_count(weapon_ammo[weapon]) < (int)(ammo_rate * ammo_time) ? user->get_ammo_count(weapon_ammo[weapon]) : (int)(ammo_rate * ammo_time));
			ammo_time -= (int)(ammo_rate * ammo_time) * (1.0f / ammo_rate);
		}
	}
	if ((state == WPS_IDLE || delta > 0.2f) && command & WPF_FIRE) {
		int variant = attack_anim;
		if (pose.ladder == true) {
			if (pose.ladder_back == true)
				variant = ladder_back_attack_anim;
			else if (pose.ladder_left == true)
				variant = ladder_left_attack_anim;
			else
				variant = ladder_attack_anim;
		} else if (pose.swinging == true) {
			variant = swing_attack_anim;
		} else if (pose.up == true) {
			variant = up_attack_anim;
		} else if (pose.crouched == true) {
			variant = crouch_attack_anim;
		}
		if (variant != last_variant || state == WPS_IDLE || state == WPS_NONE) {
			play_weapon_anim(WPS_ATTACKING, variant);
			last_variant = variant;
		}
		last_shot = now;
		state = WPS_ATTACKING;
		status |= WPF_FIRE;
		if (beam && !beam->active) {
			if (start_sound) {
				snd_position(start_sound, get_world_pos());
				snd_play(start_sound);
			}
			beam->set_beam_active(true);
			if (beam_light)
				beam_light->activate.send(sid, uid, 1);
		}
		if (attack_sound && !snd_playing(attack_sound))
			snd_play(attack_sound);
		else if (attack_sound && snd_paused(attack_sound))
			snd_resume(attack_sound);
	} else if (state == WPS_ATTACKING) {
		if (time > next_shake) {
			vec3_t push(0.0f, 0.0f, 1.0f);
			push.rotate_yaw(rand() % 360);
			push *= 2000.0f;
			game_module->apply_joystick_force(push[0], push[2], 0.02f);
			next_shake = time + 0.02f;
		}
		if (anim_done == true) {
			if (delta > idle_delay || !(command & WPF_DRAWN)) {
				if (!pose.ladder)
					fade_weapon_anim(0.1f, true);
				state = WPS_IDLE;
			} else {
				pause_weapon_anim();
			}
		}
	}
}

void actor_weap_gray_e::update_beam_aim()
{
	vec3_t dir;
	vec3_t pos;
	vec3_t offset(19.0f, -6.0f, 2.0f);

	get_aim_direction(&dir);
	transform_weapon_point(&pos, offset);
	if (beam_light && pose.up == true)
		beam_light->mass.r_position.set(0.0f, 40.0f, 0.0f);
	else
		beam_light->mass.r_position.set(0.0f, 0.0f, 40.0f);
	beam->beam_direction = dir;
	beam->muzzle_origin = pos;
	beam->trace_origin = pos;
	beam->damage = proj_damage;
	if (owner && owner->type & 2 && owner->type_user & 0x100) {
		matrix_t &m = ((object_e *)owner)->mass.axial.matrix;
		vec3_t a(0.0f, 0.0f, 0.0f);
		vec3_t b(0.0f, 1.0f, 1.0f);
		vec3_t c(0.0f, 0.0f, 1.0f);
		vec4_t plane;
		m.mult_point(&a);
		m.mult_point(&b);
		m.mult_point(&c);
		points_compute_equation(a, b, c, &plane, 0.01f);
		get_plane_normal_point(beam->trace_origin, plane, &beam->trace_origin, 0);
	}
}

void actor_weap_gray_e::get_drip_launch(vec3_t *pos, vec3_t *dir)
{
	if (model_inst) {
		int bone = skmod_get_bone_index(model_inst, "weapon2");
		if (bone != -1) {
			skmod_get_bone_transform(model_inst, bone, &bone_matrix);
			pos->set(19.0f, -6.0f, 2.0f);
			bone_matrix.mult_point(pos);
			mass.axial.matrix.mult_point(pos);
			beam_start = *pos;
			beam_back.set(0.0f, -6.0f, 2.0f);
			bone_matrix.mult_point(&beam_back);
			mass.axial.matrix.mult_point(&beam_back);
			*dir = beam_start - beam_back;
			dir->normalize();
		}
	}
}

void actor_weap_gray_e::draw(const vec3_t &camera)
{
	actor_weap_muzzle_light_e::draw(camera);
}

void actor_weap_gray_e::transform_weapon_point(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		int bone = skmod_get_bone_index(model_inst, "weapon2");
		if (bone != -1) {
			matrix_t m;
			*out = offset;
			skmod_get_bone_transform(model_inst, bone, &m);
			m.mult_point(out);
			if (owner && owner->type & 2 && owner->type_user & 0x100) {
				actor_player_e *player = (actor_player_e *)owner;
				if (player->state_id == 6) {
					if (player->extra_rotation.length_squared() > 0.0001f)
						(*out)[2] *= 0.5f;
					else
						(*out)[0] *= 0.5f;
				}
			}
			update_transforms();
			mass.axial.matrix.mult_point(out);
			if (owner && owner->type & 2 && owner->type_user & 0x100) {
				tmatcher_t matcher;
				matcher.reset_rules(true);
				matcher.deny_superset(2, 0x1000, false);
				matcher.deny_superset(2, 0x400, false);
				matcher.deny_superset(2, 0x800, false);
				matcher.deny_superset(0x200000, 0x400, false);
				matcher.deny_superset(0x100, 0x10000, false);
				matcher.deny_superset(0x100, 0x20000, false);
				matcher.deny_superset(2, 0x80, false);
				matcher.deny_superset(2, 0x20000000, false);
				matcher.deny_superset(2, 0x100, false);
				colldesc_t *hit = phys_ray_test(server, ((object_e *)owner)->get_world_pos(), *out, &matcher, &matcher);
				if (hit)
					*out = hit->local_pos;
			}
		}
	}
}

void actor_weap_gray_e::update_muzzle_drips()
{
	if (!draw_enabled) {
		allow_muzzle_drips = false;
	} else if (owner) {
		if (owner->type & 2 && owner->type_user & 0x100) {
			player_stats_t *stats = ((actor_player_e *)owner)->live_stats;
			if (stats) {
				if (stats->ammo[2] < 1)
					allow_muzzle_drips = false;
				else
					allow_muzzle_drips = true;
			}
		}
	} else {
		allow_muzzle_drips = true;
	}
}
