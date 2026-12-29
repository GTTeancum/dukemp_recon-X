// Names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_plasma_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "game/loop_forever.h"
#include "p3/p3_defs.h"
#include <float.h>
#pragma hdrstop
#include "game/gen/actor_weap_pcannon_e.h"

static weapon_anim_set_t weapon_anims;
static const float CHARGE_TIME = 4.0f;
static const float PROJ_DISTANCE = 10.0f;
const char *classname_actor_weap_pcannon = "actor_weap_pcannon";

actor_weap_pcannon_e::actor_weap_pcannon_e()
{
	dryfire = 0;
	charge_sound = 0;
	discharge_sound = 0;
	attack_sound = 0;
	field_c24 = false;
	charge = 0.0f;
	wanted_charge = 0.0f;
	charge_time = 0.0f;
	proj_damage = 150.0f;
	proj_min_damage = 5.0f;
	proj_ammo_min = 10.0f;
	proj_ammo_rate = 40.0f;
	ammo_charge = 0.025f;
	charge_anim = 0;
	up_charge_anim = 1;
	ladder_right_charge_anim = 2;
	ladder_left_charge_anim = 3;
	ladder_back_charge_anim = 4;
	swing_charge_anim = 5;
	ladder_right_idle_anim = 6;
	ladder_left_idle_anim = 7;
	ladder_back_idle_anim = 8;
	attack_anim = 9;
	weak_attack_anim = 10;
	up_attack_anim = 11;
	up_weak_attack_anim = 12;
	ladder_left_attack_anim = 13;
	ladder_right_attack_anim = 14;
	ladder_left_weak_attack_anim = 15;
	ladder_right_weak_attack_anim = 16;
	ladder_back_attack_anim = 17;
	ladder_back_weak_attack_anim = 18;
	swing_attack_anim = 19;
	swing_weak_attack_anim = 20;
	crouch_attack_anim = 21;
	crouch_weak_attack_anim = 22;
	idle_kind = -1;
	cur_charge_anim = -1;
	open_anim = 0;
	closed_anim = 0;
	opening_anim = 0;
	closing_anim = 0;
	chamber_anim = 0;
	chamber_data = 0;
	discharged = false;
	next_shake = 0.0f;
	cooldown = 0.0f;
}

actor_weap_pcannon_e::~actor_weap_pcannon_e()
{
}

void actor_weap_pcannon_e::read_weapon_property(const char *key, def_obj_t *def)
{
	actor_weap_muzzle_light_e::read_weapon_property(key, def);
	if (strcmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	} else if (strcmp("proj_min_damage", key) == 0) {
		proj_min_damage = def->get_real(key, -1);
	} else if (strcmp("idle_delay", key) == 0) {
		idle_delay = def->get_real(key, -1);
	} else if (strcmp("proj_ammo_min", key) == 0) {
		proj_ammo_min = def->get_real(key, -1);
	} else if (strcmp("proj_ammo_rate", key) == 0) {
		float rate = def->get_real(key, -1);
		proj_ammo_rate = rate;
		if (!(rate > 0.0f))
			rate = 0.0001f;
		ammo_charge = 1.0f / rate;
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

void actor_weap_pcannon_e::init()
{
	actor_weap_muzzle_light_e::init();
	if (snd_new) {
		dryfire = snd_new("sounds/e05/weap/pc_dryfire.ogg", 0, (entity_proc_t *)-1);
		charge_sound = snd_new("sounds/e05/weap/pc_charge.ogg", 0, (entity_proc_t *)-1);
		discharge_sound = snd_new("sounds/e05/weap/pc_discharge.ogg", 0, (entity_proc_t *)-1);
		attack_sound = snd_new("sounds/e05/weap/pc_attack.ogg", 0, (entity_proc_t *)-1);
	}
	weapon_anims.add_ref();
	load_weapon_anims(&weapon_anims, "pcannon_anims");
	load_weapon_properties("pcannon_desc");
	open_anim = skmod_load_animation("models/e05/weap/pcannon_open.grn");
	closed_anim = skmod_load_animation("models/e05/weap/pcannon_closed.grn");
	opening_anim = skmod_load_animation("models/e05/weap/pcannon_opening.grn");
	closing_anim = skmod_load_animation("models/e05/weap/pcannon_closing.grn");
	srv_kill(server, game_module->spawn_unsaved_script(server, "scripts/proj/plasma.sc", 0));
}

void actor_weap_pcannon_e::destroy()
{
	actor_weap_muzzle_light_e::destroy();
	if (dryfire)
		snd_delete(dryfire);
	dryfire = 0;
	if (charge_sound)
		snd_delete(charge_sound);
	charge_sound = 0;
	if (discharge_sound)
		snd_delete(discharge_sound);
	discharge_sound = 0;
	if (attack_sound)
		snd_delete(attack_sound);
	attack_sound = 0;
	if (open_anim)
		skmod_unload_animation(open_anim);
	open_anim = 0;
	if (closed_anim)
		skmod_unload_animation(closed_anim);
	closed_anim = 0;
	if (opening_anim)
		skmod_unload_animation(opening_anim);
	opening_anim = 0;
	if (closing_anim)
		skmod_unload_animation(closing_anim);
	closing_anim = 0;
	weapon_anims.release();
}

void actor_weap_pcannon_e::c_handler()
{
	if (owner) {
		update_unholster();
		update_holster();
		run_ladder();
		actor_weap_muzzle_light_e::c_handler();
		if (state == 6) {
			draw_enabled = true;
		}
	}
}

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_pcannon_e::update_holster()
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

void actor_weap_pcannon_e::pre_draw()
{
	actor_weap_muzzle_light_e::pre_draw();
	run();
}

void actor_weap_pcannon_e::run_ladder()
{
	if (pose.ladder == true) {
		int kind;
		int variant;
		if (pose.ladder_back == true) {
			variant = ladder_back_idle_anim;
			kind = 2;
		} else if (pose.ladder_left == true) {
			variant = ladder_left_idle_anim;
			kind = 0;
		} else {
			variant = ladder_right_idle_anim;
			kind = 1;
		}
		if (state == WPS_IDLE) {
			if (idle_kind >= 0 && idle_kind <= 2) {
				if (kind != idle_kind)
					play_weapon_anim(WPS_ATTACKING, variant);
				else if (anim_done == true)
					pause_weapon_anim();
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

// Every weapon has its own copy; the linker folded them to one (0x587f0).
void actor_weap_pcannon_e::update_unholster()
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

void actor_weap_pcannon_e::run()
{
	vec3_t offset(0.0f, 0.0f, 0.0f);
	vec3_t pos, dir;
	bool fire = true;
	float time = get_time();

	now = get_time();
	cooldown = __max(0.0f, cooldown - (float)server->loc_tdelta);
	float idle_time = now - last_shot;
	transform_weapon_point(&pos, offset);
	get_aim_direction(&dir);
	pos += dir * charge * PROJ_DISTANCE;
	status &= ~WPF_FIRE;
	if (cooldown <= 0.0f && owner && command & WPF_FIRE && owner->type & 2 && owner->type_user & 0x10) {
		int rounds = 0;
		bool empty = false;
		fire = false;
		status |= WPF_FIRE;
		charge_time += (float)server->loc_tdelta;
		wanted_charge = __min(1.0f, charge_time / CHARGE_TIME) - charge;
		if (charge < ammo_charge) {
			int got = ((actor_game_fielder_e *)owner)->consume_ammo(weapon_ammo[weapon], (int)proj_ammo_min);
			if (got == proj_ammo_min)
				charge = __max(wanted_charge, ammo_charge);
			else
				empty = true;
		} else {
			while (wanted_charge >= ammo_charge) {
				wanted_charge -= ammo_charge;
				rounds++;
			}
			int got = ((actor_game_fielder_e *)owner)->consume_ammo(weapon_ammo[weapon], rounds);
			if (got)
				charge += got * ammo_charge;
		}
		if (empty) {
			if (dryfire && !snd_playing(dryfire)) {
				snd_position(dryfire, get_world_pos());
				snd_play(dryfire);
			}
			game_module->apply_joystick_force(0.0f, 2000.0f, 0.05f);
			request_weapon_switch();
			fire = true;
			wanted_charge = 0.0f;
		}
		if (charge > 0.0f) {
			if (charge_sound)
				snd_position(charge_sound, get_world_pos());
			if (charge_sound && !(old_command & WPF_FIRE) && !snd_playing(charge_sound))
				snd_play(charge_sound);
			if (model_inst && opening_anim && chamber_data != opening_anim && chamber_data != open_anim) {
				if (chamber_anim)
					skmod_remove_anim(model_inst, chamber_anim);
				chamber_anim = skmod_add_animation(model_inst, opening_anim);
				if (chamber_anim) {
					skmod_set_anim_parm(model_inst, chamber_anim, 6, 0.0);
					skmod_set_anim_parm(model_inst, chamber_anim, 8, 0.0);
					skmod_set_anim_parm(model_inst, chamber_anim, 3, 1.0);
				}
				chamber_data = opening_anim;
			}
		}
		actor_proj_plasma_e *ball = (actor_proj_plasma_e *)projectiles.get_first();
		if (!ball && charge > 0.0f)
			ball = new_projectile();
		if (ball) {
			ball->mass.r_position = pos;
			ball->set_transforms_dirty();
			if (time > next_shake) {
				vec3_t shake(0.0f, 0.0f, 1.0f);
				shake.rotate_yaw_rad(DEG2RAD((float)(rand() % 360)));
				float force = charge * 15000.0f;
				shake *= force;
				game_module->apply_joystick_force(shake[0], shake[2], 0.01f);
				next_shake = time + 0.01f;
			}
			float damage = (proj_damage - proj_min_damage) * charge + proj_min_damage;
			if (game_module->state->stats.power[2] > 0.0f)
				ball->set_projectile_property("proj_damage", damage * power_scale);
			else
				ball->set_projectile_property("proj_damage", damage);
			ball->set_projectile_property("scale", __max(0.1f, damage / proj_damage));
			if (ball->sound)
				snd_volume(ball->sound, __max(0.3f, damage / proj_damage));
			if (charge_time > CHARGE_TIME * 0.5f)
				ball->set_projectile_property("finger_total", (int)(charge_time * 3.0f));
			else
				ball->set_projectile_property("finger_total", 0.0f);
			ball->ignore_contact((entity_t *)owner, 0.2f, true, true);
			ball->ignore_contact(this, 0.2f, true, true);
			run_charge_anim();
			if (open_anim && chamber_data != open_anim && (!chamber_anim || skmod_anim_finished(model_inst, chamber_anim))) {
				if (chamber_anim)
					skmod_remove_anim(model_inst, chamber_anim);
				chamber_anim = skmod_add_animation(model_inst, open_anim);
				if (chamber_anim) {
					skmod_set_anim_parm(model_inst, chamber_anim, 3, loop_forever);
					skmod_set_anim_parm(model_inst, chamber_anim, 6, 0.0);
					skmod_set_anim_parm(model_inst, chamber_anim, 8, 0.0);
				}
				chamber_data = open_anim;
			}
		}
	} else if (state == WPS_ATTACKING) {
		status |= WPF_FIRE;
		if (anim_done == true) {
			if (!(idle_time > idle_delay) && command & WPF_DRAWN) {
				pause_weapon_anim();
			} else {
				if (!pose.ladder)
					fade_weapon_anim(0.1f, true);
				state = WPS_IDLE;
			}
		}
	}
	if (charge > 0.0f && (fire || discharged))
		launch(pos, dir);
}

void actor_weap_pcannon_e::launch(const vec3_t &pos, const vec3_t &dir)
{
	int variant;
	actor_proj_plasma_e *ball;
	vec3_t velocity;

	projectiles.pos = projectiles.list.get_first();
	ball = projectiles.pos ? (actor_proj_plasma_e *)projectiles.list.get_ptr(projectiles.pos) : 0;
	if (!ball) {
		discharged = false;
		return;
	}
	status |= WPF_FIRE;
	if (charge > 0.5f)
		variant = attack_anim;
	else
		variant = weak_attack_anim;
	if (pose.ladder) {
		if (pose.ladder_back && charge > 0.5f)
			variant = ladder_back_attack_anim;
		else if (pose.ladder_back)
			variant = ladder_back_weak_attack_anim;
		else if (pose.ladder_left && charge > 0.5f)
			variant = ladder_left_attack_anim;
		else if (pose.ladder_left)
			variant = ladder_left_weak_attack_anim;
		else if (charge > 0.5f)
			variant = ladder_right_attack_anim;
		else
			variant = ladder_right_weak_attack_anim;
	} else if (pose.swinging == true) {
		if (charge > 0.5f)
			variant = swing_attack_anim;
		else
			variant = swing_weak_attack_anim;
	} else if (pose.up && charge > 0.5f) {
		variant = up_attack_anim;
	} else if (pose.up) {
		variant = up_weak_attack_anim;
	} else if (pose.crouched && charge > 0.5f) {
		variant = crouch_attack_anim;
	} else if (pose.crouched) {
		variant = crouch_weak_attack_anim;
	}
	projectiles.pos = projectiles.list.get_first();
	ball = (actor_proj_plasma_e *)projectiles.list.get_ptr(projectiles.pos);
	if (owner && owner->type & 2 && owner->type_user & 0x100) {
		vec3_t recoil;
		((actor_player_e *)owner)->get_recoil_dir(&recoil);
		game_module->apply_joystick_force((charge < 0.3f ? 0.3f : charge) * recoil[0] * 15000.0f, recoil[1] * (charge < 0.3f ? 0.3f : charge) * 15000.0f, 0.05f);
	}
	c_item_t *model = get_anim_model();
	if (model && cur_anim)
		skmod_set_anim_parm(model, cur_anim, 4, 1.0);
	ball->set_launch_weapon(0);
	ball->set_projectile_property("destroy_time", (float)server->loc_time + 5.0f);
	ball->exploded = false;
	if (discharged) {
		if (discharge_sound)
			snd_play(discharge_sound);
		if (owner && owner->type & 2) {
			vec3_t force(0.0f, 0.0f, 0.0f);
			((actor_base_e *)owner)->take_damage(7, (float)((game_module->state->difficulty + 1) * 5), force, this, this);
		}
		srv_kill(server, ball);
		if (projectiles.list.get_count())
			projectiles.list.remove_first();
		actor_debris_e *debris = (actor_debris_e *)game_module->spawn_unsaved_entity(server, classname_actor_debris, 0);
		if (debris) {
			if (strcmp("actor_debris", debris->get_classname()) == 0) {
				debris->set_debris_type("sparks");
				debris->set_debris_value("force_multiplier", 1.5f);
				debris->set_debris_value("amount_min", 15.0f);
				debris->set_debris_value("amount_max", 20.0f);
				debris->set_debris_value("scale_min", 0.4f);
				debris->set_debris_value("scale_max", 0.6f);
				debris->set_debris_value("flare_deg", 360.0f);
				debris->set_particle_shader("shaders/particles/spark.shd");
				debris->particles.oriented = true;
				debris->mass.r_position = ball->get_world_pos();
			}
			debris->init();
		}
		discharged = false;
		charge_time = 0.0f;
		cooldown = 2.0f;
	} else {
		get_launch_velocity(&velocity, dir);
		velocity += dir * ((1.0f - charge) * 200.0f + 300.0f);
		ball->apply_acceleration(velocity);
		if (attack_sound)
			snd_play(attack_sound);
	}
	if (closing_anim) {
		if (chamber_anim)
			skmod_remove_anim(model_inst, chamber_anim);
		chamber_anim = skmod_add_animation(model_inst, closing_anim);
		if (chamber_anim) {
			skmod_set_anim_parm(model_inst, chamber_anim, 6, 0.0);
			skmod_set_anim_parm(model_inst, chamber_anim, 8, 0.0);
			skmod_set_anim_parm(model_inst, chamber_anim, 3, 1.0);
		}
		chamber_data = closing_anim;
	}
	if (charge_sound && snd_playing(charge_sound))
		snd_stop(charge_sound);
	play_weapon_anim(WPS_ATTACKING, variant);
	charge = 0.0f;
	wanted_charge = 0.0f;
	charge_time = 0.0f;
	last_shot = now;
	state = WPS_ATTACKING;
}

void actor_weap_pcannon_e::transform_weapon_point(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		int bone = skmod_get_bone_index(model_inst, "fire");
		if (bone != -1) {
			matrix_t m;
			*out = offset;
			skmod_get_bone_transform(model_inst, bone, &m);
			m.mult_point(out);
			mass.axial.matrix.mult_point(out);
		}
	}
}

actor_proj_plasma_e *actor_weap_pcannon_e::new_projectile()
{
	vec3_t offset(0.0f, 0.0f, 0.0f);
	vec3_t pos, dir;

	transform_weapon_point(&pos, offset);
	get_aim_direction(&dir);
	actor_proj_plasma_e *ball = (actor_proj_plasma_e *)srv_spawn_script(server, "scripts/proj/plasma.sc", 0);
	if (ball && ball->type & 2 && ball->type_user & 0x400) {
		ball->mass.r_position = pos;
		ball->set_shooter(get_wielder());
		track_projectile(ball);
		if (ball->get_classname() == classname_actor_proj_plasma)
			ball->exploded = true;
	}
	return ball;
}

void actor_weap_pcannon_e::draw(const vec3_t &camera)
{
	actor_weap_muzzle_light_e::draw(camera);
	projectiles.pos = projectiles.list.get_first();
	if (projectiles.pos) {
		actor_proj_plasma_e *ball = (actor_proj_plasma_e *)projectiles.list.get_ptr(projectiles.pos);
		if (ball) {
			vec3_t offset(0.0f, 0.0f, 0.0f);
			vec3_t pos, dir;
			transform_weapon_point(&pos, offset);
			get_aim_direction(&dir);
			ball->mass.r_position = pos + dir * charge * PROJ_DISTANCE;
			ball->set_transforms_dirty();
			if (ball->get_classname() == classname_actor_proj_plasma)
				ball->draw_plasma_ball();
		}
	}
}

void actor_weap_pcannon_e::precache_weapon_assets()
{
	precache_sound("sounds/e01/weap/ge_dryfire.ogg", 0);
	precache_sound("sounds/e05/weap/pc_dryfire.ogg", 0);
	precache_sound("sounds/e05/weap/pc_charge.ogg", 0);
	precache_sound("sounds/e05/weap/pc_discharge.ogg", 0);
	precache_sound("sounds/e05/weap/pc_attack.ogg", 0);
}

void actor_weap_pcannon_e::get_launch_velocity(vec3_t *velocity, const vec3_t &dir)
{
	get_wielder_velocity(velocity);
	if (velocity->length_squared() < 1.0f) {
		velocity->set(0.0f, 0.0f, 0.0f);
		return;
	}
	vec3_t v = *velocity;
	vec3_t d = dir;
	v.normalize();
	d.normalize();
	float f = vec3_dot(v, d);
	if (f <= 0.0f) {
		velocity->set(0.0f, 0.0f, 0.0f);
		return;
	}
	*velocity = d * (velocity->length() * f);
}

void actor_weap_pcannon_e::run_charge_anim()
{
	int variant = charge_anim;

	if (pose.ladder == true) {
		if (pose.ladder_back == true)
			variant = ladder_back_charge_anim;
		else if (pose.ladder_left == true)
			variant = ladder_left_charge_anim;
		else
			variant = ladder_right_charge_anim;
	} else if (pose.swinging) {
		variant = swing_charge_anim;
	} else if (pose.up) {
		variant = up_charge_anim;
	}
	if (cur_charge_anim != variant || anim_done) {
		cur_charge_anim = variant;
		play_weapon_anim(WPS_ATTACKING, variant);
	}
	c_item_t *model = get_anim_model();
	if (model && cur_anim)
		skmod_set_anim_parm(model, cur_anim, 4, charge);
}
