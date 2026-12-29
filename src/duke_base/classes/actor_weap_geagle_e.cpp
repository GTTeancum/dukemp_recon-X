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
#include "game/gen/actor_weap_geagle_e.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_geagle = "actor_weap_geagle";

actor_weap_geagle_e::actor_weap_geagle_e()
{
	shot_pending = false;
	casings = 0;
	smoke = 0;
	shots = 0;
	proj_damage = 10.0f;
	auto_reload_time = 2.0f;
	auto_reload_left = 0.0f;
	reloading = false;
	clip_amount = 3;
	shot_delay = 0.2f;
	auto_fire_time = 0.2f;
	reload_time = 1.0f;
	reload_time_multiplier = 1.0f;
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
	attack_sounds[2] = 0;
	attack_sounds[1] = 0;
	attack_sounds[0] = 0;
	dryfire = 0;
	reload_sound = 0;
	attack_anim = 0;
	up_attack_anim = 1;
	reload_anim = 2;
	ladder_left_attack_anim = 3;
	ladder_left_idle_anim = 4;
	ladder_left_reload_anim = 5;
	ladder_attack_anim = 6;
	ladder_idle_anim = 7;
	ladder_reload_anim = 8;
	ladder_back_attack_anim = 9;
	ladder_back_idle_anim = 10;
	ladder_back_reload_anim = 11;
	swing_attack_anim = 12;
	swing_reload_anim = 13;
	idle_kind = -1;
	shot_ready = true;
	released = true;
	fire_queued = false;
}

actor_weap_geagle_e::~actor_weap_geagle_e()
{
}

void actor_weap_geagle_e::destroy()
{
	actor_weap_muzzle_light_e::destroy();
	if (flash.shader)
		ci_dec_refs(flash.shader);
	flash.shader = 0;
	if (attack_sounds[0])
		snd_delete(attack_sounds[0]);
	if (attack_sounds[1])
		snd_delete(attack_sounds[1]);
	if (attack_sounds[2])
		snd_delete(attack_sounds[2]);
	if (dryfire)
		snd_delete(dryfire);
	if (reload_sound)
		snd_delete(reload_sound);
	weapon_anims.release();
}

void actor_weap_geagle_e::read_weapon_property(const char *key, def_obj_t *def)
{
	actor_weap_muzzle_light_e::read_weapon_property(key, def);
	if (strcmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	} else if (strcmp("auto_fire_time", key) == 0) {
		auto_fire_time = def->get_real(key, -1);
	} else if (strcmp("auto_reload_timer", key) == 0) {
		auto_reload_time = def->get_real(key, -1);
	} else if (strcmp("reload_time", key) == 0) {
		reload_time = def->get_real(key, -1);
	} else if (strcmp("reload_time_multiplier", key) == 0) {
		reload_time_multiplier = def->get_real(key, -1);
	} else if (strcmp("clip_amount", key) == 0) {
		clip_amount = def->get_real(key, -1);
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

void actor_weap_geagle_e::init()
{
	entity_base_t *child;

	actor_weap_muzzle_light_e::init();
	if (snd_new) {
		attack_sounds[0] = snd_new("sounds/e01/weap/ge_attack1.ogg", 0, (entity_proc_t *)-1);
		attack_sounds[1] = snd_new("sounds/e01/weap/ge_attack2.ogg", 0, (entity_proc_t *)-1);
		attack_sounds[2] = snd_new("sounds/e01/weap/ge_attack3.ogg", 0, (entity_proc_t *)-1);
		dryfire = snd_new("sounds/e01/weap/ge_dryfire.ogg", 0, (entity_proc_t *)-1);
		reload_sound = snd_new("sounds/e01/weap/ge_reload.ogg", 0, (entity_proc_t *)-1);
	}
	weapon_anims.add_ref();
	load_weapon_anims(&weapon_anims, "geagle_anims");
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
	load_weapon_properties("geagle_desc");
	int count = weapon_anims.id_count;
	for (int i = 0; i < count; i++) {
		int variants = weapon_anims.anim_count(i);
		if (variants > 0) {
			for (int j = 0; j < variants; j++) {
				anim_desc_t *desc = weapon_anims.get_anim(i, j);
				if (desc->special[0] && stricmp(desc->special, "reload_group") == 0)
					desc->speed *= reload_time_multiplier;
			}
		}
	}
	reload_time /= reload_time_multiplier;
	flash.shader = mm_precache("shaders/effects/geflash.shd");
	entity_t *bullet = game_module->spawn_unsaved_entity(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		srv_kill(server, bullet);
	}
}

void actor_weap_geagle_e::c_handler()
{
	actor_weap_muzzle_light_e::c_handler();
	if (owner) {
		if (state == WPS_IDLE) {
			actor_player_e *player = game_module->get_local_player(server);
			if (owner != player || !player->is_dead()) {
				if (auto_reload_left > 0.0f) {
					float frame_time = server->loc_tdelta;
					auto_reload_left -= frame_time;
					if (auto_reload_left <= 0.0f && shots)
						start_reload(true);
				}
			}
		} else {
			auto_reload_left = auto_reload_time;
		}
		update_unholster();
		update_holster();
		update_ladder_idle();
		if (state == WPS_ATTACKING)
			draw_enabled = true;
	}
}

// Every weapon has its own copy; the linker folded them to one (0x587f0).
void actor_weap_geagle_e::update_unholster()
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

void actor_weap_geagle_e::pre_draw()
{
	entity_t::pre_draw();
	update_attack();
	if (shot_pending == true && shot_ready == true) {
		shot_pending = false;
		fire_shot();
	}
}

void actor_weap_geagle_e::update_ladder_idle()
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
		if (state == WPS_IDLE && !reloading && anim_done == true) {
			if (idle_kind >= 0 && idle_kind <= 2) {
				if (kind == idle_kind)
					pause_weapon_anim();
				else
					play_weapon_anim(WPS_ATTACKING, variant);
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

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_geagle_e::update_holster()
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

void actor_weap_geagle_e::update_attack()
{
	float delta = now - last_shot;

	if (reloading == true && delta >= shot_delay)
		reloading = false;
	if (command & WPF_FIRE) {
		if (released)
			fire_queued = true;
	} else {
		released = true;
	}
	if ((state == WPS_IDLE || delta >= shot_delay) && fire_queued) {
		int variant = attack_anim;
		fire_queued = false;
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
		}
		bool was_idle = false;
		if (state == WPS_IDLE)
			was_idle = true;
		last_shot = now;
		status |= WPF_FIRE;
		state = WPS_ATTACKING;
		if (shots != clip_amount && owner->type & 2 && owner->type_user & 0x10) {
			if (!((actor_game_fielder_e *)owner)->consume_ammo(weapon_ammo[weapon], 1)) {
				shot_delay = auto_fire_time;
				if (dryfire)
					snd_play(dryfire);
				game_module->apply_joystick_force(0.0f, 2000.0f, 0.05f);
				play_weapon_anim(WPS_ATTACKING, variant);
				request_weapon_switch();
				return;
			}
		}
		shots++;
		if (shots > clip_amount) {
			start_reload(false);
		} else {
			if (shots == clip_amount)
				start_weapon_timer(0.2f, 2);
			shot_delay = auto_fire_time;
			play_weapon_anim(WPS_ATTACKING, variant);
			shot_pending = true;
			released = false;
			if (was_idle == true) {
				start_weapon_timer(0.04f, 0);
				shot_ready = false;
			}
		}
	} else if (state == WPS_ATTACKING && anim_done == true) {
		if (!reloading && (delta > idle_delay || !(command & WPF_DRAWN))) {
			if (!pose.ladder)
				fade_weapon_anim(0.1f, true);
			state = WPS_IDLE;
		} else {
			pause_weapon_anim();
		}
	}
}

void actor_weap_geagle_e::start_reload(bool slow)
{
	if (reloading != true) {
		shot_delay = reload_time;
		idle_kind = -1;
		shots = 0;
		if (reload_sound)
			snd_play(reload_sound);
		reloading = true;
		if (pose.ladder == true) {
			if (pose.ladder_back == true)
				play_weapon_anim(WPS_ATTACKING, ladder_back_reload_anim, 1.0f, -1.0f, -1.0f, 105.0f);
			else if (pose.ladder_left == true)
				play_weapon_anim(WPS_ATTACKING, ladder_left_reload_anim, 1.0f, -1.0f, -1.0f, 105.0f);
			else
				play_weapon_anim(WPS_ATTACKING, ladder_reload_anim, 1.0f, -1.0f, -1.0f, 105.0f);
		} else if (pose.swinging == true) {
			play_weapon_anim(WPS_ATTACKING, swing_reload_anim, 1.0f, -1.0f, -1.0f, 105.0f);
		} else if (slow) {
			play_weapon_anim(WPS_ATTACKING, reload_anim, 0.75f, 0.0f, 0.1f, 105.0f);
		} else {
			play_weapon_anim(WPS_ATTACKING, reload_anim, 1.0f, -1.0f, -1.0f, 105.0f);
		}
	}
}

void actor_weap_geagle_e::fire_shot()
{
	vec3_t dir;
	vec3_t launch;

	get_aim_direction(&dir);
	transform_weapon_point(&launch, launch_offset);
	if (owner && owner->type & 2 && owner->type_user & 0x100) {
		vec3_t push;
		((actor_player_e *)owner)->get_recoil_dir(&push);
		game_module->apply_joystick_force(push[0] * 8000.0f, push[1] * 8000.0f, 0.05f);
	}
	entity_t *entity = game_module->spawn_unsaved_entity(server, classname_actor_proj_bullet, 0);
	if (entity) {
		entity->init();
		if (entity->type & 2 && entity->type_user & 0x400) {
			actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)entity;
			bullet->mass.coll_matcher.deny_ptr(owner);
			bullet->mass.stop_matcher.deny_ptr(owner);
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
	if (smoke) {
		smoke->activate.send(sid, uid, 1);
		get_aim_direction(&dir);
		transform_weapon_point(&smoke->mass.r_position, smoke_offset);
		smoke->mass.r_position += dir * smoke_dir_offset;
		mass.axial.inverse.mult_point(&smoke->mass.r_position, smoke->mass.r_position);
	}
	int i = rand() % 3;
	if (attack_sounds[i])
		snd_play(attack_sounds[i]);
	alert_monsters(250000.0f);
}

void actor_weap_geagle_e::draw(const vec3_t &camera)
{
	actor_weap_muzzle_light_e::draw(camera);
	draw_muzzle_flash(&flash);
}

void actor_weap_geagle_e::on_weapon_timer(int event)
{
	switch (event) {
	case 0:
		shot_ready = true;
		return;
	case 2:
		start_reload(false);
		return;
	default:
		return;
	}
}

// The linker folded this copy with actor_weap_base_e::transform_weapon_point (0x53e70).
void actor_weap_geagle_e::transform_weapon_point(vec3_t *out, const vec3_t &offset)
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

void actor_weap_geagle_e::precache_weapon_assets()
{
	precache_weapon_item("shaders/particles/explo.shd");
	precache_weapon_item("shaders/particles/bullet_casing.shd");
	precache_weapon_item("shaders/particles/glopptest.shd");
	precache_weapon_item("shaders/particles/smoke1.shd");
	precache_weapon_item("shaders/particles/spark1.shd");
	precache_weapon_item("scripts/explosions/decal1.sc");
	precache_weapon_item("shaders/effects/geflash.shd");
	precache_sound("sounds/e01/weap/ric1.ogg", 1);
	precache_sound("sounds/e01/weap/ric2.ogg", 1);
	precache_sound("sounds/e01/weap/ge_attack1.ogg", 0);
	precache_sound("sounds/e01/weap/ge_attack2.ogg", 0);
	precache_sound("sounds/e01/weap/ge_attack3.ogg", 0);
	precache_sound("sounds/e01/weap/ge_dryfire.ogg", 0);
	precache_sound("sounds/e01/weap/ge_reload.ogg", 0);
}
