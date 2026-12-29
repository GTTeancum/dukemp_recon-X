// Names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/effects.h"
#include "game/electric_finger.h"
#include "game/model_effect.h"
#include "game/gen/monst_base_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"
#include "p3/p3_defs.h"
#include "pmd/engine_inline.h"
#pragma hdrstop
#include "game/gen/actor_weap_x3000_e.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_x3000 = "actor_weap_x3000";

actor_weap_x3000_e::actor_weap_x3000_e()
{
	next_idle_sound = 0.0f;
	fingers = new vptrlist_t;
	fingers->init_mm(4, &game_module->mm);
	effects = 0;
	meshes = 0;
	mesh_sizes = 0;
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
	next_shake = 0.0f;
	state = WPS_IDLE;
}

actor_weap_x3000_e::~actor_weap_x3000_e()
{
}

void actor_weap_x3000_e::init()
{
	actor_weap_muzzle_light_e::init();
	fire_sound = snd_new("sounds/e08/weap/x3000_fire.ogg", 0, (entity_proc_t *)-1);
	idle_sound = snd_new("sounds/e08/weap/x3000_idle.ogg", 0, (entity_proc_t *)-1);
	loop_sound = snd_new("sounds/e08/weap/x3000_loop.ogg", 4, (entity_proc_t *)-1);
	weapon_anims.add_ref();
	load_weapon_anims(&weapon_anims, "x3000_anims");
	load_weapon_properties("x3000_desc");
	if (model_inst) {
		effect_skin_t *skin = (effect_skin_t *)((c_item_t *)model_inst)->get_mem_fix();
		effects = (electric_effect_t **)mem_sys_alloc(skmod_get_part_count(model_inst) * sizeof(electric_effect_t *));
		meshes = (vec3_t **)mem_sys_alloc(skmod_get_part_count(model_inst) * sizeof(vec3_t *));
		mesh_sizes = (int *)mem_sys_alloc(skmod_get_part_count(model_inst) * sizeof(int));
		for (int i = 0; i < skmod_get_part_count(model_inst); i++) {
			mesh_sizes[i] = skmod_copy_mesh(model_inst, i, 0, 0);
			meshes[i] = (vec3_t *)mem_sys_alloc(mesh_sizes[i]);
			electric_mesh_desc_t desc;
			desc.sparks = true;
			desc.spark_count = 1;
			desc.finger_count = 1;
			desc.vertex_count = skin->vertex_counts[i];
			desc.index_count = skin->index_counts[i];
			desc.vertices = meshes[i];
			desc.normals = desc.vertices + desc.vertex_count;
			desc.indices = (unsigned short *)(desc.normals + desc.vertex_count);
			effects[i] = new electric_effect_t;
			effects[i]->init(desc);
		}
		if (skin)
			((c_item_t *)model_inst)->unfix(1);
	}
}

void actor_weap_x3000_e::destroy()
{
	mem_sys_free(mesh_sizes);
	mesh_sizes = 0;
	for (int i = 0; i < skmod_get_part_count(model_inst); i++) {
		mem_sys_free(meshes[i]);
		delete effects[i];
	}
	mem_sys_free(meshes);
	meshes = 0;
	mem_sys_free(effects);
	effects = 0;
	snd_delete(fire_sound);
	fire_sound = 0;
	snd_delete(idle_sound);
	idle_sound = 0;
	free_fingers();
	weapon_anims.release();
	if (fire_sound)
		snd_delete(fire_sound);
	fire_sound = 0;
	if (idle_sound)
		snd_delete(idle_sound);
	idle_sound = 0;
	if (loop_sound)
		snd_delete(loop_sound);
	loop_sound = 0;
	actor_weap_muzzle_light_e::destroy();
}

void actor_weap_x3000_e::read_weapon_property(const char *key, def_obj_t *def)
{
	actor_weapon_e::read_weapon_property(key, def);
}

void actor_weap_x3000_e::c_handler()
{
	actor_weap_muzzle_light_e::c_handler();
	if (owner) {
		if (loop_sound && !snd_playing(loop_sound))
			snd_play(loop_sound);
		run_ladder();
		if (command & WPF_DRAWN)
			status |= WPF_DRAWN;
		else
			status &= ~WPF_DRAWN;
		if (idle_sound && get_time() >= next_idle_sound) {
			snd_play(idle_sound);
			next_idle_sound = (float)(get_time() + rand() % 5) + 10.0f;
		}
		run_fingers();
		run_effects();
		draw_enabled = true;
	}
}

void actor_weap_x3000_e::pre_draw()
{
	entity_t::pre_draw();
	run_attack();
}

void actor_weap_x3000_e::run_ladder()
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
			variant = ladder_idle_anim;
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

void actor_weap_x3000_e::run_attack()
{
	now = get_time();
	float idle_time = now - last_shot;

	if (command & WPF_FIRE) {
		int variant = attack_anim;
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
		fire();
	} else {
		last_shot = now;
		if (anim_done == true && state == WPS_ATTACKING) {
			state = WPS_NONE;
			if (!(idle_time > idle_delay) && command & WPF_DRAWN)
				pause_weapon_anim();
			else if (!pose.ladder)
				fade_weapon_anim(0.1f, true);
		}
	}
}

// Kills every monster in sight.
void actor_weap_x3000_e::fire()
{
	bool hit = false;
	vec3_t pos;
	vec3_t top;
	vec3_t offset(0.0f, 0.0f, 0.0f);

	transform_flash_point(&pos, offset);
	spawn_search("s=%d?t=%d?g=%d", sid, 2, 0x20);
	for (monst_base_e *monster = (monst_base_e *)spawn_search_get(); monster; monster = (monst_base_e *)spawn_search_get()) {
		if (monster->model_enabled && monster->health > 0.0f) {
			hit = true;
			monster->take_damage(0, 1000.0f, vec3_t(0.0f, 0.0f, 0.0f), this, (entity_t *)owner);
			add_finger(pos, monster->get_world_pos());
		}
	}
	spawn_search_stop();
	if (hit) {
		top = get_world_pos();
		top[1] += 1000.0f;
		add_finger(pos, top);
		snd_play(fire_sound);
	}
}

void actor_weap_x3000_e::add_finger(vec3_t start, vec3_t end)
{
	vptrlist_t::node_t *node = fingers->get_first();
	vec3_t pos;
	vec3_t offset(0.0f, 0.0f, 0.0f);

	transform_flash_point(&pos, offset);
	while (node)
		node = fingers->get_next(node);
	electric_finger_t *finger = new electric_finger_t;
	finger->init(20);
	fingers->append(finger);
	finger->fixed_end = true;
	finger->face_camera = true;
	finger->start = start;
	finger->end = end;
	finger->active = true;
	finger->start_time = server->loc_time;
}

void actor_weap_x3000_e::run_fingers()
{
	vptrlist_t::node_t *node = fingers->get_first();
	vec3_t pos;
	vec3_t offset(0.0f, 0.0f, 0.0f);
	bool active = false;

	transform_flash_point(&pos, offset);
	while (node) {
		electric_finger_t *finger = (electric_finger_t *)fingers->get_ptr(node);
		node = fingers->get_next(node);
		finger->start = pos;
		finger->update(server);
		active |= finger->active;
		if (finger->active && (float)server->loc_time - finger->start_time > 0.5f)
			finger->active = false;
	}
	if ((float)server->loc_time > next_shake) {
		vec3_t shake(0.0f, 0.0f, 1.0f);
		shake.rotate_yaw_rad(DEG2RAD((float)(rand() % 360)));
		if (active)
			shake *= 10000.0f;
		else
			shake *= 1500.0f;
		game_module->apply_joystick_force(shake[0], shake[2], 0.01f);
		next_shake = (float)server->loc_time + 0.01f;
	}
}

void actor_weap_x3000_e::draw_fingers()
{
	for (vptrlist_t::node_t *node = fingers->get_first(); node; node = fingers->get_next(node))
		((electric_finger_t *)fingers->get_ptr(node))->draw();
}

void actor_weap_x3000_e::free_fingers()
{
	for (vptrlist_t::node_t *node = fingers->get_first(); node; node = fingers->get_next(node)) {
		((electric_finger_t *)fingers->get_ptr(node))->release();
		delete (electric_finger_t *)fingers->get_ptr(node);
	}
	fingers->remove_all();
	delete fingers;
	fingers = 0;
}

void actor_weap_x3000_e::run_effects()
{
	if (model_inst) {
		for (int i = 0; i < skmod_get_part_count(model_inst); i++) {
			skmod_copy_mesh(model_inst, i, meshes[i], mesh_sizes[i]);
			effects[i]->update(server);
		}
	}
}

void actor_weap_x3000_e::draw_effects(const vec3_t &camera)
{
	if (model_inst) {
		for (int i = 0; i < skmod_get_part_count(model_inst); i++)
			effects[i]->draw(camera);
	}
}

void actor_weap_x3000_e::draw(const vec3_t &camera)
{
	update_transforms();
	actor_weap_muzzle_light_e::draw(camera);
	draw_fingers();
	if (draw_enabled) {
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		draw_effects(camera);
		rend_pop();
	}
}

void actor_weap_x3000_e::precache_weapon_assets()
{
}
