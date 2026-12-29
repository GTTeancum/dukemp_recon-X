// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/loop_forever.h"
#include "game/gen/babe_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "p3/if_rend.h"
#include "game/game_types.h"
#include "game/give_types.h"
#include <float.h>
#include <stdio.h>
#include <stddef.h>

const char *classname_babe = "babe";


static const int NUM_BABE_SOUNDS = 9;

static const char *babe_sounds[NUM_BABE_SOUNDS] = {
	"sounds/e01/voice/ba_help1.ogg", "sounds/e01/voice/ba_help2.ogg", "sounds/e01/voice/ba_help3.ogg",
	"sounds/e01/voice/ba_help4.ogg", "sounds/e01/voice/ba_help5.ogg", "sounds/e01/voice/ba_rescue1.ogg",
	"sounds/e01/voice/ba_rescue2.ogg", "sounds/e01/voice/ba_rescue3.ogg", "sounds/e01/voice/ba_rescue4.ogg"
};

static const char *enum_model[] = { "short hair w/dress", (const char *)0, "long hair w/skirt", (const char *)1, "short hair w/pants", (const char *)2, "no hair w/pants", (const char *)3, 0 };
static const char *enum_skin[] = { "blonde hair", (const char *)0, "dark hair", (const char *)1, "black hair", (const char *)2, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_model = 0;
static int def_skin = 0;

evalue_def_t babe_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(babe_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t babe_e::evd_model = { &babe_e::evd_rotation, "model", 0, &def_model, ET_ENUM, 0x0, sizeof(int), -1, offsetof(babe_e, model), -1, -1, 0, ME_INT, (void *)enum_model };
evalue_def_t babe_e::evd_skin = { &babe_e::evd_model, "skin", 0, &def_skin, ET_ENUM, 0x0, sizeof(int), -1, offsetof(babe_e, skin), -1, -1, 0, ME_INT, (void *)enum_skin };

babe_e::babe_e()
{
	model = def_model;
	skin = def_skin;
	voice_sound = 0;
	container_open_sound = 0;
	bound_anim = 0;
	release_anim = 0;
	babe_idle_anim = 0;
	dance_anims[0] = 0;
	dance_anims[1] = 0;
	container_model = 0;
	container_open_anim = 0;
	container_fx_part = 0;
	container_fx_brightness = 1.0f;
	babe_anim_control = 0;
	container_anim_control = 0;
	beep_shader = 0;
	beep_brightness = 0.0f;
	next_beep_time = 0.0f;
	beep_sound = 0;
	rescue_state = 0;
	release_time = 0.0f;
	set_dimensions(vec3_t(20.0f, 56.0f, 20.0f));
	activated_pin.assign((pin_assign_t)2);
	activated_pin.set_type((pin_type_t)0);
	regp(&activated_pin, "activated");
}

babe_e::~babe_e()
{
}

void babe_e::init()
{
	activated_item_e::init();
	if (skin > 1 && model < 3) {
		skin = 1;
	}
	mass.physics = 1;
	set_dimensions(vec3_t(20.0f, 56.0f, 20.0f));
	for (int i = 0; i < NUM_BABE_SOUNDS; i++) {
		snd_delete(snd_new(babe_sounds[i], 0, (entity_proc_t *)-1));
	}
	container_open_sound = snd_new("sounds/e01/monst/babe_cont_open.ogg", 0, server);
	bound_anim = skmod_load_animation("models/e01/monst/babe_bound.grn");
	release_anim = skmod_load_animation("models/e01/monst/babe_release.grn");
	dance_anims[0] = skmod_load_animation("models/e01/monst/babe_dance1.grn");
	dance_anims[1] = skmod_load_animation("models/e01/monst/babe_dance2.grn");
	babe_idle_anim = skmod_load_animation("models/e01/monst/babe_idle.grn");
	char model_name[256];
	char skin_name[256];
	sprintf(model_name, "models/e01/monst/babe%d.grn", model + 1);
	sprintf(skin_name, "models/e01/monst/babe%d_%d.shd", model + 1, skin + 1);
	set_model_skin(model_name, skin_name);
	sprintf(skin_name, "models/e01/monst/babe%d_%da.shd", model + 1, skin + 1);
	set_part_skin_by_name("access", skin_name);
	container_model = skmod_alloc("models/e01/monst/babe_cont.grn", 0, 0);
	if (container_model) {
		container_fx_part = skmod_get_part_index(container_model, "babe_cont_fx");
		for (int j = 0; j < skmod_get_part_count(container_model); j++) {
			skmod_set_shader_by_name(container_model, "models/e01/monst/babe_cont.shd", j);
		}
		skmod_set_shader_by_name(container_model, "models/e01/monst/babe_cont_fx.shd", container_fx_part);
	}
	container_open_anim = skmod_load_animation("models/e01/monst/babe_cont_open.grn");
	container_open_loop = skmod_load_animation("models/e01/monst/babe_cont_open_loop.grn");
	schedule_ai_request(get_time() + rand() % 5 + 5.0, 5);
	beep_shader = mm_precache("shaders/effects/red_beep.shd");
	beep_sound = snd_new("sounds/e01/monst/babe_cont_beep.ogg", 1, server);
	next_beep_time = get_time() + (rand() % 100) * 0.1f;
	set_babe_animation(bound_anim, true);
}

void babe_e::destroy()
{
	activated_item_e::destroy();
	if (voice_sound) {
		snd_delete(voice_sound);
	}
	if (container_open_sound) {
		snd_delete(container_open_sound);
	}
	skmod_unload_animation(bound_anim);
	skmod_unload_animation(release_anim);
	skmod_unload_animation(babe_idle_anim);
	skmod_unload_animation(dance_anims[0]);
	skmod_unload_animation(dance_anims[1]);
	skmod_unload_animation(container_open_anim);
	skmod_unload_animation(container_open_loop);
	if (container_model) {
		skmod_free(container_model);
	}
	ci_dec_refs(beep_shader);
	beep_shader = 0;
	if (beep_sound) {
		snd_delete(beep_sound);
	}
	beep_sound = 0;
}

void babe_e::c_handler()
{
	game_module->get_local_player(server);
	model_e::c_handler();
	if (rescue_state == 1 || rescue_state == 3) {
		if (!babe_anim_control || skmod_anim_finished(model_inst, babe_anim_control)) {
			set_babe_animation(babe_idle_anim, true);
			rescue_state = 2;
			schedule_ai_request(get_time() + rand() % 10 + 5.0, 5);
			is_activated = false;
		}
	}
	if (is_activated && container_model) {
		beep_brightness = 0.0f;
		container_fx_brightness = __max(0.0f, container_fx_brightness - (float)server->loc_tdelta * 2.0f);
		if (container_anim_control && skmod_anim_finished(container_model, container_anim_control)) {
			skmod_remove_anim(container_model, container_anim_control);
			container_anim_control = 0;
		}
		if (container_fx_part != -1) {
			char c = container_fx_brightness * 255.0f;
			skmod_set_color(container_model, container_fx_part, (((((c << 8) | c) << 8) | c) << 8) | c);
		}
	}
	if (rescue_state == 0) {
		if (beep_brightness > 0.0f) {
			beep_brightness -= (float)server->loc_tdelta * 2.0f;
		}
		if (get_time() >= next_beep_time) {
			beep_brightness = 1.0f;
			next_beep_time = (float)server->loc_time + 2.0f;
			if (beep_sound) {
				snd_position(beep_sound, get_world_pos());
				snd_distances(beep_sound, 175.0f, 1000.0f);
				snd_play(beep_sound);
			}
		}
	}
	if (release_time > 0.0f && (float)server->loc_time >= release_time) {
		int help = rand() % 4 + 5;
		play_voice(help, false);
		set_babe_animation(release_anim, false);
		actor_player_e *player = game_module->get_local_player(server);
		if (player) {
			player->play_voice("rescue", 2.2f, false, false);
		}
		release_time = 0.0f;
	}
}

void babe_e::activate_item(entity_t *user)
{
	if (is_activated) {
		return;
	}
	activated_pin.send(sid, uid, 1);
	if ((user->type & 2) && (user->type_user & 0x100)) {
		actor_player_e *player = (actor_player_e *)user;
		if (rescue_state == 0) {
			player->send_give_event(GIVE_BOMB, 0, 1, true, true);
			player->send_give_event(GIVE_HEALTH, 0, 20, true, true);
			open_container(false);
			if (container_open_sound) {
				snd_play(container_open_sound);
			}
		}
		player->set_state(1);
		rescue_state = 1;
		release_time = (float)server->loc_time + 0.25f;
		activated_item_e::activate_item(user);
	}
}

void babe_e::play_voice(int index, bool positional)
{
	int flags = 0;
	if (positional) {
		flags = 1;
	}
	if (index >= 0 && index < NUM_BABE_SOUNDS) {
		if (voice_sound) {
			snd_delete(voice_sound);
		}
		voice_sound = snd_new(babe_sounds[index], flags, server);
		if (voice_sound) {
			if (positional) {
				snd_position(voice_sound, get_world_pos());
				snd_distances(voice_sound, 500.0f, 1500.0f);
			}
			snd_play(voice_sound);
		}
	}
}

void babe_e::set_babe_animation(skmod_anim_t *data, bool loop)
{
	if (babe_anim_control) {
		skmod_remove_anim(model_inst, babe_anim_control);
	}
	babe_anim_control = skmod_add_animation(model_inst, data);
	if (babe_anim_control && loop) {
		skmod_set_anim_parm(model_inst, babe_anim_control, 3, loop_forever);
	}
}

void babe_e::store_user_state(void *file)
{
	int version = 1;
	activated_item_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &is_activated, 1);
	vfs_write(file, &rescue_state, 4);
}

void babe_e::restore_user_state(void *file)
{
	int version;
	activated_item_e::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &is_activated, 1);
	vfs_read(file, &rescue_state, 4);
	if (rescue_state > 0) {
		set_babe_animation(babe_idle_anim, true);
		if (container_model && container_open_loop) {
			if (container_anim_control) {
				skmod_remove_anim(container_model, container_anim_control);
			}
			container_anim_control = skmod_add_animation(container_model, container_open_loop);
			if (container_anim_control) {
				skmod_set_anim_parm(container_model, container_anim_control, 3, loop_forever);
			}
			if (container_fx_part > 0) {
				skmod_set_color(container_model, container_fx_part, 0);
			}
		}
	}
}

void babe_e::open_container(bool at_end)
{
	if (container_model && container_open_anim) {
		if (container_anim_control) {
			skmod_remove_anim(container_model, container_anim_control);
		}
		container_anim_control = skmod_add_animation(container_model, container_open_anim);
		if (container_anim_control) {
			skmod_set_anim_parm(container_model, container_anim_control, 3, 1.0);
			if (at_end) {
				skmod_set_anim_parm(container_model, container_anim_control, 1, skmod_get_anim_parm(container_model, container_anim_control, 0));
			}
		}
	}
}

void babe_e::handle_ai_request(double, unsigned char)
{
	if (rescue_state == 0) {
		play_voice(rand() % 4, true);
	} else if (rescue_state == 2) {
		set_babe_animation(dance_anims[rand() % 2], false);
		rescue_state = 3;
	}
	schedule_ai_request(get_time() + rand() % 10 + 10.0, 5);
}

void babe_e::draw(const vec3_t &camera)
{
	activated_item_e::draw(camera);
	update_transforms();
	if (model_enabled) {
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		if (container_model) {
			skmod_draw(container_model);
		}
		rend_pop();
		rend_push();
		rend_identity();
		if (beep_brightness > 0.0f && beep_shader) {
			matrix_t transform = mass.axial.matrix;
			int bone = skmod_get_bone_index(container_model, "flare");
			vec3_t to_camera;
			rend_get_camera(&to_camera);
			skmod_get_bone_transform(container_model, bone, &transform);
			vec3_t flare;
			transform.mult_point(&flare, vec3_t(0.0f, 0.0f, 0.0f));
			mass.axial.matrix.mult_point(&flare);
			to_camera = to_camera - flare;
			to_camera.normalize();
			to_camera *= 10.0f;
			sprite_t sprite;
			sprite.size = 0.1f;
			sprite.pos = flare + to_camera;
			sprite.color = beep_brightness * 255.0f;
			sprite.color |= ((((sprite.color << 8) | sprite.color) << 8) | sprite.color) << 8;
			sprite.uv0 = vec2_t(0.0f, 0.0f);
			sprite.uv1 = vec2_t(1.0f, 1.0f);
			rend_sprite(beep_shader, mass.r_position, 0.0f, 1, &sprite, 1.0f, 1.0f, false, -1.0f);
		}
		rend_pop();
	}
}

int babe_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	int command_count = 0;
	int point_count = 0;
	points[point_count] = mass.c_rotation;
	ypr_2_cartes(&points[point_count], points[point_count]);
	points[point_count] *= mass.dimensions[2] * 2.0f;
	const vec3_t &pos = mass.r_position;
	points[point_count] += pos;
	points[point_count + 1] = pos;
	commands[command_count].type = DTE_LINE;
	commands[command_count].offset = point_count;
	commands[command_count].count = 2;
	commands[command_count].color = 0xff00c0c0;
	point_count += 2;
	command_count++;
	game_module->append_bounds_outline(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xff00c0c0);
	return command_count;
}
