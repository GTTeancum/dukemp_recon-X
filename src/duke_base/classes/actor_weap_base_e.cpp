// Names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_base_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "p3/p3_defs.h"
#pragma hdrstop
#include "game/gen/actor_weap_base_e.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_base = "actor_weap_base";

actor_weap_base_e::actor_weap_base_e()
{
	dryfire = 0;
	fire = false;
	smoke = 0;
	proj_damage = 5.0f;
	fire_delay = 0.1f;
	smoke_offset.set(0.0f, 0.0f, 0.0f);
	smoke_dir_offset = 0.0f;
	launch_offset.set(0.0f, 0.0f, 0.0f);
	launch_dir_offset = 0.0f;
	attack_anim = 0;
	up_attack_anim = 1;
	ladder_left_attack_anim = 2;
	ladder_left_idle_anim = 3;
	ladder_attack_anim = 4;
	ladder_idle_anim = 5;
	ladder_back_attack_anim = 6;
	ladder_back_idle_anim = 7;
	idle_kind = -1;
}

actor_weap_base_e::~actor_weap_base_e()
{
}

void actor_weap_base_e::destroy()
{
	actor_weap_muzzle_light_e::destroy();
	sounds.release();
	if (dryfire)
		snd_delete(dryfire);
	dryfire = 0;
	weapon_anims.release();
}

void actor_weap_base_e::read_weapon_property(const char *key, def_obj_t *def)
{
	actor_weap_muzzle_light_e::read_weapon_property(key, def);
	if (strcmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	} else if (strcmp("launch_offset", key) == 0) {
		launch_offset = def->get_point(key, -1);
	} else if (strcmp("launch_dir_offset", key) == 0) {
		launch_dir_offset = def->get_real(key, -1);
	} else if (strcmp("smoke_offset", key) == 0) {
		smoke_offset = def->get_point(key, -1);
	} else if (strcmp("smoke_dir_offset", key) == 0) {
		smoke_dir_offset = def->get_real(key, -1);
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

void actor_weap_base_e::init()
{
	actor_weap_muzzle_light_e::init();
	if (snd_new)
		dryfire = snd_new("sounds/e01/weap/ge_dryfire.ogg", 0, (entity_proc_t *)-1);
	weapon_anims.add_ref();
	load_weapon_anims(&weapon_anims, "arifle_anims");
	for (entity_base_t *child = child_list; child; child = child->next_in_context) {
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
	load_weapon_properties("base_desc");
}

void actor_weap_base_e::c_handler()
{
	static float last_time = 0.0f;
	static int frames = 0;
	static int frames_per_second = 0;

	actor_weap_muzzle_light_e::c_handler();
	if (owner) {
		update_unholster();
		update_holster();
		update_ladder_idle();
		fire_delay = 0.01f;
		frames++;
		float time = server->loc_time;
		float delta = time - last_time;
		if (delta >= 1.0f) {
			last_time = time;
			frames_per_second = (1.0f / delta) * frames;
			frames = 0;
		}
	}
}

// Every weapon has its own copy; the linker folded them to one (0x587f0).
void actor_weap_base_e::update_unholster()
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
void actor_weap_base_e::update_holster()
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

void actor_weap_base_e::pre_draw()
{
	entity_t::pre_draw();
	update_attack();
	if (fire == true) {
		fire = false;
		fire_shot();
	}
}

void actor_weap_base_e::update_ladder_idle()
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

void actor_weap_base_e::update_attack()
{
	now = get_time();
	float delta = now - last_shot;
	if ((state == WPS_IDLE || delta > fire_delay) && command & WPF_FIRE) {
		int variant = attack_anim;
		if (pose.ladder == true) {
			if (pose.ladder_back == true)
				variant = ladder_back_attack_anim;
			else if (pose.ladder_left == true)
				variant = ladder_left_attack_anim;
			else
				variant = ladder_attack_anim;
		} else if (pose.up == true) {
			variant = up_attack_anim;
		}
		if (play_weapon_anim(WPS_ATTACKING, variant)) {
			status |= WPF_FIRE;
			last_shot = now;
			state = WPS_ATTACKING;
			if (owner->type & 2 && owner->type_user & 0x10)
				((actor_game_fielder_e *)owner)->consume_ammo(weapon_ammo[weapon], 1);
			fire = true;
		}
	} else if (state == WPS_ATTACKING && anim_done == true) {
		if (delta > idle_delay || !(command & WPF_DRAWN)) {
			if (!pose.ladder)
				fade_weapon_anim(0.1f, true);
			state = WPS_IDLE;
		} else {
			pause_weapon_anim();
		}
	}
}

void actor_weap_base_e::transform_weapon_point(vec3_t *out, const vec3_t &offset)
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

void actor_weap_base_e::fire_shot()
{
	vec3_t pos, dir;

	transform_weapon_point(&pos, launch_offset);
	get_aim_direction(&dir);
	entity_t *entity = game_module->spawn_unsaved_entity(server, classname_actor_proj_base, 0);
	if (entity) {
		entity->init();
		if (entity->type & 2 && entity->type_user & 0x400) {
			actor_proj_damage_e *projectile = (actor_proj_damage_e *)entity;
			vec3_t up;
			up[0] = 0.0f;
			up[1] = 0.0f;
			up[2] = 1.0f;
			vec3_t rotation;
			rotation = vec3_t(0.0f, 0.0f, rand() % 360);
			vec3_t velocity;

			up.rotate(rotation);
			cartes_2_ypr(&rotation, dir);
			up.rotate(rotation);
			projectile->mass.r_position = pos + dir * launch_dir_offset;
			get_wielder_velocity(&velocity);
			velocity[1] = 0.0f;
			dir = dir.rotate_delta(vec3_t(-5.0f, 0.0f, 0.0f));
			float spread = 5 - rand() % 10;
			dir = dir.rotate_delta(vec3_t(spread, 0.0f, 0.0f));
			velocity += dir * (600.0f - rand() % 300);
			projectile->apply_acceleration(velocity);
			projectile->ignore_contact((entity_t *)owner, 0.2f, true, false);
			if (game_module->state->stats.power[2] > 0.0f)
				projectile->set_projectile_property("proj_damage", proj_damage * power_scale);
			else
				projectile->set_projectile_property("proj_damage", proj_damage);
			projectile->set_shooter((actor_base_e *)get_wielder());
		}
	}
	if (smoke) {
		smoke->activate.send(sid, uid, 1);
		get_aim_direction(&dir);
		transform_weapon_point(&smoke->mass.r_position, smoke_offset);
		smoke->mass.r_position += dir * smoke_dir_offset;
		mass.axial.inverse.mult_point(&smoke->mass.r_position, smoke->mass.r_position);
	}
}

void actor_weap_base_e::draw(const vec3_t &camera)
{
	actor_weap_muzzle_light_e::draw(camera);
}

void actor_weap_base_e::precache_weapon_assets()
{
}
