// Names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_bullet_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "p3/if_ci.h"
#include "p3/p3_defs.h"
#pragma hdrstop
#include "game/gen/actor_weap_shotgun_e.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_shotgun = "actor_weap_shotgun";

actor_weap_shotgun_e::actor_weap_shotgun_e()
{
	shot_ready = false;
	casings = 0;
	smoke = 0;
	proj_damage = 10.0f;
	auto_fire_time = 0.2f;
	casing_offset.set(0.0f, 0.0f, 0.0f);
	casing_dir_offset = 0.0f;
	smoke_offset.set(0.0f, 0.0f, 0.0f);
	smoke_dir_offset = 0.0f;
	launch_offset.set(0.0f, 0.0f, 0.0f);
	launch_dir_offset = 0.0f;
	flash.shader = 0;
	flash.active = false;
	flash.texcoords[0].set(0.0f, 0.0f);
	flash.texcoords[1].set(1.0f, 0.0f);
	flash.texcoords[2].set(0.0f, 1.0f);
	flash.texcoords[3].set(1.0f, 0.0f);
	flash.texcoords[4].set(1.0f, 1.0f);
	flash.texcoords[5].set(0.0f, 1.0f);
	flash.colors[0] = 0xffffffff;
	flash.colors[1] = 0xffffffff;
	flash.colors[2] = 0xffffffff;
	flash.colors[3] = 0xffffffff;
	flash.colors[4] = 0xffffffff;
	flash.colors[5] = 0xffffffff;
	light_offset.set(0.0f, 0.0f, 0.0f);
	light_dir_offset = 0.0f;
	attack_sound = 0;
	dryfire = 0;
	pump_sound = 0;
	attack_anim = 0;	// the relative numbers are a guess: plain ones make the function too small to inline the constructor of flash
	up_attack_anim = attack_anim + 1;
	ladder_left_attack_anim = up_attack_anim + 1;
	ladder_left_idle_anim = ladder_left_attack_anim + 1;
	ladder_attack_anim = ladder_left_idle_anim + 1;
	ladder_idle_anim = ladder_attack_anim + 1;
	ladder_back_attack_anim = ladder_idle_anim + 1;
	ladder_back_idle_anim = ladder_back_attack_anim + 1;
	swing_attack_anim = ladder_back_idle_anim + 1;
	crouch_attack_anim = swing_attack_anim + 1;
	idle_kind = -1;
	dryfire_delay = 0.0f;
	attack_end = 0.0f;
	pump_anim = 0;
}

actor_weap_shotgun_e::~actor_weap_shotgun_e()
{
}

void actor_weap_shotgun_e::init()
{
	entity_base_t *child;

	actor_weap_muzzle_light_e::init();
	if (snd_new) {
		attack_sound = snd_new("sounds/e01/weap/sg_attack.ogg", 0, (entity_proc_t *)-1);
		dryfire = snd_new("sounds/e01/weap/sg_dryfire.ogg", 0, (entity_proc_t *)-1);
		pump_sound = snd_new("sounds/e01/weap/sg_pump.ogg", 0, (entity_proc_t *)-1);
	}
	weapon_anims.add_ref();
	load_weapon_anims(&weapon_anims, "shotgun_anims");
	for (child = child_list; child; child = child->next_in_context) {
		if (child->type & 2 && stricmp(child->name, "casingdebris") == 0 && strcmp("actor_debris", child->get_classname()) == 0) {
			casings = (actor_debris_e *)child;
			casings->set_debris_value("force_multiplier", 1.0f);
			casings->set_debris_value("amount_min", 1.0f);
			casings->set_debris_value("amount_max", 1.0f);
			casings->set_debris_value("scale_min", 1.0f);
			casings->set_debris_value("scale_max", 1.0f);
			casings->set_debris_value("flare_deg", 0.0f);
			casings->particles.sprite_width = 0.2f;
			casings->particles.sprite_height = 0.1f;
			casings->set_spin_range(-1080.0f, 1080.0f);
			casings->set_particle_shader("shaders/particles/pigoid_shell_casing.shd");
			casings->set_casing_sound("sounds/e01/other/sg_shell.ogg");
			break;
		}
	}
	for (child = child_list; child; child = child->next_in_context) {
		if (child->type & 2 && stricmp(child->name, "smokedebris") == 0 && strcmp("actor_debris", child->get_classname()) == 0) {
			smoke = (actor_debris_e *)child;
			smoke->set_debris_value("force_multiplier", 1.0f);
			smoke->set_debris_value("amount_min", 2.0f);
			smoke->set_debris_value("amount_max", 2.0f);
			smoke->set_debris_value("scale_min", 2.0f);
			smoke->set_debris_value("scale_max", 2.0f);
			smoke->set_debris_value("flare_deg", 10.0f);
			break;
		}
	}
	pump_anim = skmod_load_animation("models/e01/weap/shotgun_pump.grn");
	load_weapon_properties("shotgun_desc");
	flash.shader = mm_precache("shaders/effects/sgflash.shd");
	entity_t *bullet = game_module->spawn_unsaved_entity(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		srv_kill(server, bullet);
	}
}

void actor_weap_shotgun_e::destroy()
{
	actor_weap_muzzle_light_e::destroy();
	if (flash.shader)
		ci_dec_refs(flash.shader);
	flash.shader = 0;
	if (attack_sound)
		snd_delete(attack_sound);
	if (dryfire)
		snd_delete(dryfire);
	if (pump_sound)
		snd_delete(pump_sound);
	if (pump_anim)
		skmod_unload_animation(pump_anim);
	weapon_anims.release();
}

void actor_weap_shotgun_e::read_weapon_property(const char *key, def_obj_t *def)
{
	actor_weap_muzzle_light_e::read_weapon_property(key, def);
	if (strcmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	} else if (strcmp("auto_fire_time", key) == 0) {
		auto_fire_time = def->get_real(key, -1);
	} else if (strcmp("launch_offset", key) == 0) {
		launch_offset = def->get_point(key, -1);
	} else if (strcmp("launch_dir_offset", key) == 0) {
		launch_dir_offset = def->get_real(key, -1);
	} else if (strcmp("muzzle_light_offset", key) == 0) {
		light_offset = def->get_point(key, -1);
	} else if (strcmp("muzzle_light_dir_offset", key) == 0) {
		light_dir_offset = def->get_real(key, -1);
	} else if (strcmp("smoke_offset", key) == 0) {
		smoke_offset = def->get_point(key, -1);
	} else if (strcmp("smoke_dir_offset", key) == 0) {
		smoke_dir_offset = def->get_real(key, -1);
	} else if (strcmp("casing_offset", key) == 0) {
		casing_offset = def->get_point(key, -1);
	} else if (strcmp("casing_dir_offset", key) == 0) {
		casing_dir_offset = def->get_real(key, -1);
	} else if (strcmp("idle_delay", key) == 0) {
		idle_delay = def->get_real(key, -1);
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

void actor_weap_shotgun_e::c_handler()
{
	actor_weap_muzzle_light_e::c_handler();
	if (owner) {
		update_unholster();
		update_holster();
		run_ladder();
		if (state == 6) {
			draw_enabled = true;
		}
	}
}

// Every weapon has its own copy; the linker folded them to one (0x587f0).
void actor_weap_shotgun_e::update_unholster()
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
		play_weapon_anim(WPS_IDLE);
		state = WPS_IDLE;
	}
}

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_shotgun_e::update_holster()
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

void actor_weap_shotgun_e::pre_draw()
{
	entity_t::pre_draw();
	run_attack();
	if (shot_ready) {
		shot_ready = false;
		fire();
	}
}

void actor_weap_shotgun_e::run_ladder()
{
	if (state == WPS_IDLE) {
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
			if (kind != idle_kind)
				play_weapon_anim(WPS_ATTACKING, variant);
			else if (anim_done)
				pause_weapon_anim();
			idle_kind = kind;
		} else if (idle_kind >= 0) {
			idle_kind = -1;
			fade_weapon_anim(0.1f, true);
		} else if (attack_end != 0.0f && get_time() - attack_end > 0.3f) {
			fade_weapon_anim(0.1f, true);
			attack_end = 0.0f;
		}
	}
}

void actor_weap_shotgun_e::run_attack()
{
	dryfire_delay -= (float)server->loc_tdelta;
	bool pressed = (command & WPF_FIRE) != 0;
	if (state != WPS_ATTACKING && pressed) {
		if (owner->type & 2 && owner->type_user & 0x10) {
			if (!((actor_game_fielder_e *)owner)->consume_ammo(weapon_ammo[weapon], weapon_shot_ammo[weapon])) {
				if (dryfire_delay <= 0.0f && dryfire) {
					snd_play(dryfire);
					dryfire_delay = 0.3f;
				}
				game_module->apply_joystick_force(0.0f, 2000.0f, 0.05f);
				request_weapon_switch();
				return;
			}
		}
		int variant = attack_anim;
		state = WPS_ATTACKING;
		status |= WPF_FIRE;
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
		play_weapon_anim(WPS_ATTACKING, variant);
		if (model_inst && pump_anim) {
			skmod_control_t anim = skmod_add_animation(model_inst, pump_anim);
			if (anim)
				skmod_release_anim(model_inst, anim);
		}
		start_weapon_timer(0.0f, 0);
		start_weapon_timer(0.4f, 1);
	} else if (state == WPS_ATTACKING) {
		if (anim_done) {
			pause_weapon_anim();
			state = WPS_IDLE;
			attack_end = (float)server->loc_time;
		}
	}
}

void actor_weap_shotgun_e::fire()
{
	vec3_t dir;
	vec3_t launch;

	get_aim_direction(&dir);
	transform_weapon_point(&launch, launch_offset);
	if (owner && owner->type & 2 && owner->type_user & 0x100) {
		vec3_t push;
		((actor_player_e *)owner)->get_recoil_dir(&push);
		game_module->apply_joystick_force(push[0] * 10000.0f, push[1] * 10000.0f, 0.1f);
	}
	entity_t *entity = game_module->spawn_unsaved_entity(server, classname_actor_proj_bullet, 0);
	if (entity) {
		entity->init();
		if (entity->type & 2 && entity->type_user & 0x400) {
			actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)entity;
			bullet->tracer_color = 0xff40ffff;
			if (pose.crouched == true)
				bullet->tracer_offset.set(0.0f, 30.0f, 0.0f);
			else
				bullet->tracer_offset.set(0.0f, 20.0f, 0.0f);
			get_shot_origin(&bullet->mass.r_position);
			bullet->mass.position_velocity = dir;
			bullet->ignore_contact((entity_t *)owner, 0.2f, true, false);
			if (game_module->state->stats.power[2] > 0.0f)
				bullet->set_projectile_property("proj_damage", proj_damage * power_scale);
			else
				bullet->set_projectile_property("proj_damage", proj_damage);
			bullet->hits_remaining = 1.0f;
			bullet->set_shooter(get_wielder());
			bullet->decal_count = 4;
			bullet->handler();
		}
	}
	light_time = now + 0.05f;
	light_state = 1;
	transform_weapon_point(&light_position, light_offset);
	light_position += dir * light_dir_offset;
	mass.axial.inverse.mult_point(&light_position, light_position);
	flash.end_time = now + 0.1f;
	flash.active = true;
	flash.position_valid = false;
	if (smoke) {
		smoke->activate.send(sid, uid, 1);
		get_aim_direction(&dir);
		transform_weapon_point(&smoke->mass.r_position, smoke_offset);
		smoke->mass.r_position += dir * smoke_dir_offset;
		mass.axial.inverse.mult_point(&smoke->mass.r_position, smoke->mass.r_position);
	}
	if (attack_sound)
		snd_play(attack_sound);
	alert_monsters(250000.0f);
}

void actor_weap_shotgun_e::draw(const vec3_t &camera)
{
	actor_weap_muzzle_light_e::draw(camera);
	draw_muzzle_flash(&flash);
}

void actor_weap_shotgun_e::on_weapon_timer(int event)
{
	vec3_t dir;

	get_aim_direction(&dir);
	switch (event) {
	case 1:
		if (pump_sound)
			snd_play(pump_sound);
		if (casings) {
			casings->activate.send(sid, uid, 1);
			transform_weapon_point(&casings->mass.r_position, casing_offset);
			casings->mass.r_position += dir * casing_dir_offset;
			mass.axial.inverse.mult_point(&casings->mass.r_position, casings->mass.r_position);

			vec3_t up(0.0f, 0.0f, 1.0f);
			vec3_t back = dir * -1.0f;
			vec3_t rotation(60.0f, rand() % 5 + 15.0f, 0.0f);
			up.rotate(rotation);
			cartes_2_ypr(&rotation, back);
			up.rotate(rotation);
			cartes_2_ypr(&casings->mass.c_rotation, up);
		}
		break;
	case 0:
		shot_ready = true;
		break;
	}
}

// The linker folded this copy with actor_weap_base_e::transform_weapon_point (0x53e70).
void actor_weap_shotgun_e::transform_weapon_point(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		int bone = skmod_get_bone_index(model_inst, "weapon");
		if (bone != -1) {
			matrix_t m;
			*out = offset;
			skmod_get_bone_transform(model_inst, bone, &m);
			m.mult_point(out);
			mass.axial.matrix.mult_point(out);
		}
	}
}

void actor_weap_shotgun_e::precache_weapon_assets()
{
	precache_weapon_item("shaders/particles/explo.shd");
	precache_weapon_item("shaders/particles/pigoid_shell_casing.shd");
	precache_weapon_item("shaders/particles/smoke1.shd");
	precache_weapon_item("shaders/particles/spark1.shd");
	precache_weapon_item("scripts/explosions/decal1.sc");
	precache_weapon_item("shaders/effects/sgflash.shd");
	precache_sound("sounds/e01/weap/ric1.ogg", 1);
	precache_sound("sounds/e01/weap/ric2.ogg", 1);
	precache_sound("sounds/e01/weap/sg_attack.ogg", 0);
	precache_sound("sounds/e01/weap/sg_dryfire.ogg", 0);
	precache_sound("sounds/e01/weap/sg_pump.ogg", 0);
	precache_sound("sounds/e01/other/sg_shell.ogg", 0);
}
