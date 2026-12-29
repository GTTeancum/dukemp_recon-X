// Names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/actor_weap_arifle_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_bullet_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_defs.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_arifle = "actor_weap_arifle";

actor_weap_arifle_e::actor_weap_arifle_e()
{
	attack_loop = 0;
	attack_end = 0;
	loop_state = 0;
	dryfire = 0;
	spin_up_sound = 0;
	spin_down_sound = 0;
	spinning = false;
	next_dryfire = 0.0f;
	loop_stop_time = 0.0f;
	rounds = 0;
	spin = 0.0f;
	spun_up = false;
	spin_up_time = 0.0f;
	casings = 0;
	smoke = 0;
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
	proj_damage = 5.0f;
	shot_time = 1.0f;
	rounds_per_sec = 1;
	casing_offset.set(0.0f, 0.0f, 0.0f);
	casing_dir_offset = 0.0f;
	smoke_offset.set(0.0f, 0.0f, 0.0f);
	smoke_dir_offset = 0.0f;
	launch_offset.set(0.0f, 0.0f, 0.0f);
	launch_dir_offset = 0.0f;
	cone_ang_start = 15.0f;
	cone_ang_end = 0.0f;
	cone_ang_time = 10.0f;
	cone_time = cone_ang_time;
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
	field_d58 = 0;
	field_d5c = 1;
	flare = 0;
	flare_end = 0.0;
	burst = 0;
}

actor_weap_arifle_e::~actor_weap_arifle_e()
{
}

void actor_weap_arifle_e::destroy()
{
	actor_weap_muzzle_light_e::destroy();
	if (flash.shader)
		ci_dec_refs(flash.shader);
	flash.shader = 0;
	if (attack_loop)
		snd_delete(attack_loop);
	attack_loop = 0;
	if (attack_end)
		snd_delete(attack_end);
	attack_end = 0;
	if (dryfire)
		snd_delete(dryfire);
	dryfire = 0;
	if (spin_up_sound)
		snd_delete(spin_up_sound);
	spin_up_sound = 0;
	if (spin_down_sound)
		snd_delete(spin_down_sound);
	spin_down_sound = 0;
	if (flare)
		skmod_free(flare);
	flare = 0;
	weapon_anims.release();
}

void actor_weap_arifle_e::read_weapon_property(const char *key, def_obj_t *def)
{
	actor_weap_muzzle_light_e::read_weapon_property(key, def);
	if (strcmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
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
	} else if (strcmp("cone_ang_start", key) == 0) {
		cone_ang_start = def->get_real(key, -1);
	} else if (strcmp("cone_ang_end", key) == 0) {
		cone_ang_end = def->get_real(key, -1);
	} else if (strcmp("cone_ang_time", key) == 0) {
		cone_ang_time = def->get_real(key, -1);
	} else if (strcmp("spin_up_time", key) == 0) {
		spin_up_time = def->get_real(key, -1);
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
	} else if (strcmp("rounds_per_sec", key) == 0) {
		rounds_per_sec = def->get_int(key, -1);
		if (rounds_per_sec < 1)
			rounds_per_sec = 1;
		shot_time = 1.0f / rounds_per_sec;
	}
}

void actor_weap_arifle_e::init()
{
	entity_base_t *child;

	actor_weap_muzzle_light_e::init();
	if (snd_new) {
		attack_loop = snd_new("sounds/e02/weap/ar_attack_loop.ogg", 4, (entity_proc_t *)-1);
		attack_end = snd_new("sounds/e02/weap/ar_attack_end.ogg", 0, (entity_proc_t *)-1);
		dryfire = snd_new("sounds/e02/weap/ar_dryfire.ogg", 0, (entity_proc_t *)-1);
	}
	weapon_anims.add_ref();
	load_weapon_anims(&weapon_anims, "arifle_anims");
	for (child = child_list; child; child = child->next_in_context) {
		if (child->type & 2 && stricmp(child->name, "casingdebris") == 0 && strcmp("actor_debris", child->get_classname()) == 0) {
			casings = (actor_debris_e *)child;
			casings->force_multiplier = 2.0f;
			casings->time_multiplier = 0.5f;
			casings->amount_min = 100;
			casings->amount_max = 100;
			casings->scale_min = 1.0f;
			casings->scale_max = 1.0f;
			casings->flare_degree = 15.0f;
			casings->particles.sprite_width = 0.3f;
			casings->particles.sprite_height = 0.1f;
			casings->set_spin_range(-1080.0f, 1080.0f);
			break;
		}
	}
	for (child = child_list; child; child = child->next_in_context) {
		if (child->type & 2 && stricmp(child->name, "smokedebris") == 0 && strcmp("actor_debris", child->get_classname()) == 0) {
			smoke = (actor_debris_e *)child;
			smoke->set_debris_value("force_multiplier", 1.0f);
			smoke->set_debris_value("amount_min", 1.0f);
			smoke->set_debris_value("amount_max", 1.0f);
			smoke->set_debris_value("scale_min", 2.0f);
			smoke->set_debris_value("scale_max", 2.0f);
			smoke->set_debris_value("flare_deg", 10.0f);
			break;
		}
	}
	load_weapon_properties("arifle_desc");
	flash.shader = mm_precache("shaders/effects/arflash.shd");
	flare = skmod_alloc("models/e01/weap/arifle_flare.grn", 0, 0);
	if (flare) {
		int count = skmod_get_part_count(flare);
		for (int i = 0; i < count; i++) {
			const char *part = skmod_get_part_name(flare, i);
			if (stricmp(part, "asflare_mid") == 0)
				skmod_set_shader_by_name(flare, "models/e01/weap/asflare_mid.shd", i);
			else if (stricmp(part, "asflare_round") == 0)
				skmod_set_shader_by_name(flare, "models/e01/weap/asflare_round.shd", i);
		}
	}
	set_part_skin_by_name("arifle_ammo_box", "models/e02/weap/arifle_ammo_box.shd");
	entity_t *bullet = game_module->spawn_unsaved_entity(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		srv_kill(server, bullet);
	}
}

void actor_weap_arifle_e::post_init()
{
	object_e::post_init();
}

void actor_weap_arifle_e::c_handler()
{
	actor_weap_muzzle_light_e::c_handler();
	if (owner) {
		if (cone_time > 0.0f) {
			float frame_time = server->loc_tdelta;
			cone_time -= frame_time;
			if (cone_time <= 0.0f)
				cone_time = 0.0f;
		}
		update_unholster();
		update_holster();
		update_spindown();
		update_spinup();
		update_ladder_idle();
		update_attack_loop();
		if (state == WPS_ATTACKING)
			draw_enabled = true;
	}
}

// Every weapon has its own copy; the linker folded them to one (0x56160).
void actor_weap_arifle_e::update_unholster()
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

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_arifle_e::update_holster()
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

void actor_weap_arifle_e::pre_draw()
{
	entity_t::pre_draw();
	queue_rounds();
	if (rounds > 0) {
		fire_rounds(rounds);
		burst -= rounds;
		rounds = 0;
	}
}

void actor_weap_arifle_e::update_ladder_idle()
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

void actor_weap_arifle_e::update_spinup()
{
	bool firing = false;

	if (command & WPF_FIRE || burst > 0)
		firing = true;
	if (firing) {
		if (!(old_command & WPF_FIRE) && burst <= 0) {
			light_state = 0;
			light_time = now + 0.05f;
		}
		spin += (float)server->loc_tdelta;
	} else {
		spin -= (float)server->loc_tdelta * 0.5f;
		if (loop_state < 3)
			loop_state = 3;
	}
	if (spin >= spin_up_time) {
		spin = spin_up_time;
		spun_up = true;
		if (loop_state == 1) {
			loop_state = 2;
			if (attack_loop && !snd_playing(attack_loop))
				snd_play(attack_loop);
		}
	} else {
		cone_time = cone_ang_time;
		spun_up = false;
		if (spin < 0.0f)
			spin = 0.0f;
	}
	if (state == WPS_IDLE && firing == true && !spun_up) {
		play_weapon_anim(WPS_ATTACKING, attack_variant());
		state = WPS_SPINUP;
		status |= WPF_FIRE;
		if (spin_down_sound && snd_playing(spin_down_sound))
			snd_stop(spin_down_sound);
		if (spin_up_sound)
			snd_play(spin_up_sound);
		if (!spinning)
			spinning = true;
	} else if ((state == WPS_SPINUP || state == WPS_IDLE) && firing == true) {
		if (anim_done == true)
			pause_weapon_anim();
		if (spun_up == true && state != WPS_ATTACKING) {
			state = WPS_ATTACKING;
			last_shot = now - (shot_time + 0.001f);
		}
	} else if (state == WPS_SPINUP && !firing) {
		state = WPS_SPINDOWN;
		if (spin_up_sound && snd_playing(spin_up_sound))
			snd_stop(spin_up_sound);
		if (spin_down_sound)
			snd_play(spin_down_sound);
		pause_weapon_anim();
	}
}

void actor_weap_arifle_e::update_spindown()
{
	bool firing = false;

	if (command & WPF_FIRE || burst > 0)
		firing = true;
	if (state == WPS_SPINDOWN && !firing) {
		if (now - last_shot > 1.0f) {
			if (!pose.ladder)
				fade_weapon_anim(0.1f, true);
			state = WPS_IDLE;
		}
	} else if (state == WPS_SPINDOWN && firing == true) {
		state = WPS_SPINUP;
	}
	switch (state) {
	case WPS_IDLE:
	case WPS_SPINDOWN:
		if (spinning == true && !firing && spin == 0.0f)
			spinning = false;
		break;
	}
}

void actor_weap_arifle_e::queue_rounds()
{
	if (state == WPS_ATTACKING) {
		now = get_time();
		if (command & WPF_FIRE)
			burst = 5;
		float delta = now - last_shot;
		if (delta >= shot_time && (command & WPF_FIRE || burst > 0)) {
			status |= WPF_FIRE;
			rounds = rounds_per_sec * delta;
			last_shot = now - (delta - rounds * shot_time);
			if (owner->type & 2 && owner->type_user & 0x10) {
				rounds = ((actor_game_fielder_e *)owner)->consume_ammo(weapon_ammo[weapon], rounds);
				if (!rounds) {
					burst = 0;
					if (now >= next_dryfire) {
						next_dryfire = now + 0.1f;
						if (dryfire)
							snd_play(dryfire);
						game_module->apply_joystick_force(0.0f, 2000.0f, 0.05f);
						request_weapon_switch();
					}
					if (loop_state < 3)
						loop_state = 3;
					last_shot = now;
					return;
				}
			}
			play_weapon_anim(WPS_ATTACKING, attack_variant());
			loop_state = 1;
		} else {
			if (!(command & WPF_FIRE) && burst <= 0)
				last_shot = now;
			if (anim_done == true) {
				state = WPS_SPINDOWN;
				if (spin_up_sound && snd_playing(spin_up_sound))
					snd_stop(spin_up_sound);
				if (spin_down_sound)
					snd_play(spin_down_sound);
				if (delta > idle_delay || !(command & WPF_DRAWN)) {
					if (!pose.ladder)
						fade_weapon_anim(0.1f, true);
				} else {
					pause_weapon_anim();
				}
			}
		}
	}
}

void actor_weap_arifle_e::transform_weapon_point(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		update_transforms();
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

void actor_weap_arifle_e::transform_weapon_bone_point(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		update_transforms();
		int bone = skmod_get_bone_index(model_inst, "weapon");
		if (bone != -1) {
			matrix_t m;
			*out = offset;
			skmod_get_bone_transform(model_inst, bone, &m);
			m.mult_point(out);
		}
	}
}

void actor_weap_arifle_e::fire_rounds(int count)
{
	vec3_t dir;

	get_aim_direction(&dir);
	if (count && owner && owner->type & 2 && owner->type_user & 0x100) {
		vec3_t push;
		((actor_player_e *)owner)->get_recoil_dir(&push);
		game_module->apply_joystick_force(push[0] * 8000.0f, push[1] * 8000.0f, 0.03f);
	}
	for (int i = 0; i < count; i++) {
		entity_t *entity = game_module->spawn_unsaved_entity(server, classname_actor_proj_bullet, 0);
		if (entity) {
			entity->init();
			if (entity->type & 2 && entity->type_user & 0x400) {
				actor_proj_damage_e *projectile = (actor_proj_damage_e *)entity;
				float cone;
				float angle;

				if (pose.running == true)
					cone_time = cone_ang_time;
				cone = cone_ang_start - cone_ang_end;
				if (cone_ang_time <= 0.0f)
					cone = 0.0f;
				else
					cone = cone * (cone_time / cone_ang_time) + cone_ang_end;
				int range = cone * 100.0f;
				if (range > 0)
					angle = (rand() % range) * 0.01f;
				else
					angle = 0.0f;
				vec3_t up(0.0f, 0.0f, 1.0f);
				vec3_t rotation(0.0f, 0.0f, rand() % 360);
				up.rotate_yaw(angle);
				up.rotate(rotation);
				cartes_2_ypr(&rotation, dir);
				up.rotate(rotation);
				get_shot_origin(&projectile->mass.r_position);
				projectile->mass.position_velocity = up * 200.0f;
				projectile->ignore_contact((entity_t *)owner, 0.2f, true, false);
				if (game_module->state->stats.power[2] > 0.0f)
					projectile->set_projectile_property("proj_damage", proj_damage * power_scale);
				else
					projectile->set_projectile_property("proj_damage", proj_damage);
				projectile->set_shooter(get_wielder());
				projectile->hits_remaining = 1.5f;
				projectile->handler();
			}
		}
	}
	if (light_state == 0) {
		light_state = 1;
		light_time = now + 0.05f;
	}
	transform_weapon_point(&light_position, light_offset);
	light_position += dir * light_dir_offset;
	mass.axial.inverse.mult_point(&light_position, light_position);
	flash.end_time = now + 0.1f;
	flash.active = true;
	flash.position_valid = false;
	flare_end = server->loc_time + 0.05f;
	if (casings) {
		casings->activate.send(sid, uid, 1);
		transform_weapon_point(&casings->mass.r_position, casing_offset);
		casings->mass.r_position += dir * casing_dir_offset;
		mass.axial.inverse.mult_point(&casings->mass.r_position, casings->mass.r_position);

		vec3_t up(0.0f, 0.0f, 1.0f);
		vec3_t back = dir * -1.0f;
		vec3_t rotation(60.0f, rand() % 15 + 15.0f, 0.0f);
		up.rotate(rotation);
		cartes_2_ypr(&rotation, back);
		up.rotate(rotation);
		cartes_2_ypr(&casings->mass.c_rotation, up);
		if (pose.up == true)
			casings->casing_rotation = 90.0f;
		else
			casings->casing_rotation = 0.0f;
		int amount = count > 2 ? 2 : count;
		casings->amount_min = amount;
		casings->amount_max = amount;
	}
	if (smoke) {
		smoke->activate.send(sid, uid, 1);
		get_aim_direction(&dir);
		transform_weapon_point(&smoke->mass.r_position, smoke_offset);
		smoke->mass.r_position += dir * smoke_dir_offset;
		mass.axial.inverse.mult_point(&smoke->mass.r_position, smoke->mass.r_position);
	}
}

void actor_weap_arifle_e::draw(const vec3_t &camera)
{
	actor_weap_muzzle_light_e::draw(camera);
	if (server->loc_time < flare_end) {
		draw_muzzle_flare();
	}
}

void actor_weap_arifle_e::precache_weapon_assets()
{
	precache_weapon_item("shaders/particles/explo.shd");
	precache_weapon_item("shaders/particles/bullet_casing.shd");
	precache_weapon_item("shaders/particles/glopptest.shd");
	precache_weapon_item("shaders/particles/smoke1.shd");
	precache_weapon_item("shaders/particles/spark1.shd");
	precache_weapon_item("scripts/explosions/decal1.sc");
	precache_weapon_item("shaders/effects/arflash.shd");
	precache_sound("sounds/e01/weap/ric1.ogg", 1);
	precache_sound("sounds/e01/weap/ric2.ogg", 1);
	precache_sound("sounds/e01/weap/ge_dryfire.ogg", 0);
	precache_sound("sounds/e02/weap/ar_attack_loop.ogg", 0);
	precache_sound("sounds/e02/weap/ar_attack_end.ogg", 0);
	precache_sound("sounds/e02/weap/ar_spin.ogg", 4);
}

void actor_weap_arifle_e::draw_muzzle_flare()
{
	if (flare) {
		vec3_t dir, pos, ypr;
		matrix_t m, spin_matrix, light_matrix;
		float offset;

		get_aim_direction(&dir);
		transform_flash_point(&pos, vec3_t(0.0f, 0.0f, -8.0f));
		cartes_2_ypr(&ypr, dir);
		pos += dir * 15.0f;
		offset = (rand() % 60 - 30.0f) * 0.1f;
		pos[0] += offset;
		offset = (rand() % 60 - 30.0f) * 0.1f;
		pos[1] += offset;
		offset = (rand() % 60 - 30.0f) * 0.1f;
		pos[2] += offset;
		float t = ypr[0];
		ypr[0] = ypr[2];
		ypr[2] = t;
		ypr[1] -= 90.0f;
		m.unify();
		m.translate(pos);
		m.rotate(ypr);
		m.scale(vec3_t(0.112f, 0.112f, 0.112f));
		spin_matrix.unify();
		spin_matrix.rotate(vec3_t(rand() % 4 * 90, 0.0f, 0.0f));
		m = spin_matrix * m;
		light_matrix = m;
		transpose_matrix(&light_matrix);
		rend_push_mult(&m, &light_matrix);
		skmod_draw(flare);
		rend_pop();
	}
}

void actor_weap_arifle_e::update_attack_loop()
{
	switch (loop_state) {
	case 3:
		loop_state = 4;
		loop_stop_time = now + 0.05f;
		break;
	case 4:
		if (now >= loop_stop_time) {
			loop_state = 0;
			if (attack_loop && snd_playing(attack_loop)) {
				snd_stop(attack_loop);
				if (attack_end)
					snd_play(attack_end);
			}
		}
		break;
	}
}

void actor_weap_arifle_e::pre_destroy()
{
	object_e::pre_destroy();
}
