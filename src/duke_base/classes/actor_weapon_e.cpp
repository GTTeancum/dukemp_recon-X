// Names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/actor_weapon_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/actor_proj_damage_e.h"
#include "game/gen/game_track_base_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_defs.h"
#include "plugins/p3_inl.h"

actor_weapon_e::actor_weapon_e()
{
	int i;

	type_user |= 0x800;
	storeable_state = 0;
	weapon = 0;
	command = 0;
	old_command = 0;
	status = 0;
	state = WPS_NONE;
	now = 0.0f;
	last_shot = 0.0f;
	anim_class = "single";
	anim_desc = 0;
	cur_anim = 0;
	anims = 0;
	anim_stopped = false;
	fade.active = false;
	for (i = 0; i < 5; i++)
		timers[i].active = false;
	have_pre_draw = 1;
	mass.physics = 0;
	draw_enabled = false;
	projectiles.list.init_mm(2, &projectiles.mm);
	idle_delay = 1.0f;
	field_b48.set(0.0f, 0.0f, 0.0f);
	was_crouched = false;
	weapon_anims_disabled = false;
	set_dimensions(vec3_t(20.0f, 20.0f, 20.0f));
}

actor_weapon_e::~actor_weapon_e()
{
	unlink_projectiles();
	while (projectiles.list.get_count())
		projectiles.list.remove_first();
}

void actor_weapon_e::init()
{
	actor_model_e::init();
	if (model_inst) {
		for (int i = 0; i < skmod_get_part_count(model_inst); i++) {
			if (stricmp(skmod_get_part_name(model_inst, i), "hide") == 0)
				skmod_set_part_visible(model_inst, i, false);
		}
	}
}

int actor_weapon_e::find_weapon_state(const char *name)
{
	for (int i = 0; i < WPS_COUNT; i++) {
		if (stricmp(name, weapon_state_names[i]) == 0)
			return i;
	}
	return -1;
}

void actor_weapon_e::get_aim_direction(vec3_t *dir)
{
	actor_game_fielder_e *actor = (actor_game_fielder_e *)owner;
	if (actor && actor->type & 2 && actor->type_user & 0x10) {
		actor->update_transforms();
		actor->get_firing_dir(dir);
	}
}

void actor_weapon_e::get_shot_origin(vec3_t *pos)
{
	actor_game_fielder_e *actor = (actor_game_fielder_e *)owner;
	if (actor && actor->type & 2 && actor->type_user & 0x10) {
		actor->update_transforms();
		actor->get_firing_origin(pos);
	}
}

void actor_weapon_e::transform_weapon_point(vec3_t *out, const vec3_t &offset)
{
	mass.axial.matrix.mult_point(out, offset);
}

void actor_weapon_e::transform_flash_point(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		update_transforms();
		int bone = skmod_get_bone_index(model_inst, "m_flash");
		if (bone != -1) {
			matrix_t m;
			*out = offset;
			skmod_get_bone_transform(model_inst, bone, &m);
			m.mult_point(out);
			mass.axial.matrix.mult_point(out);
		}
	}
}

void actor_weapon_e::c_handler()
{
	now = server->loc_time;
	update_weapon_pose();
	if (was_crouched == true && !pose.crouched) {
		remove_weapon_anim();
	}
	was_crouched = pose.crouched;
	update_weapon_anim();
	if (!cur_anim) {
		status &= ~WPF_FIRE;
		old_command = command;
	} else {
		old_command = command;
	}
}

void actor_weapon_e::update_weapon_anim()
{
	float time = skmod_get_time();
	run_weapon_timers(time);
	if (fade.active == true && cur_anim && anims) {
		c_item_t *model = get_anim_model();
		if (model) {
			float frame_time = server->loc_tdelta;
			fade.left -= frame_time;
			if (fade.left <= 0.0f) {
				fade.active = false;
				skmod_set_anim_parm(model, cur_anim, 2, 1.0f);
				skmod_remove_anim(model, cur_anim);
				cur_anim = 0;
				if (fade.keep_status == true)
					status &= ~WPF_FIRE;
				play_weapon_anim(WPS_IDLE);
			} else {
				skmod_set_anim_parm(model, cur_anim, 4, fade.left / fade.time);
			}
		}
	}
	if (!anim_desc)
		anim_done = true;
	else if (time >= anim_end)
		anim_done = true;
	else
		anim_done = false;
}

bool actor_weapon_e::play_weapon_anim(int id, int variant, float speed, float a4, float a5, float priority)
{
	if (weapon_anims_disabled == true)
		return false;
	if (!anims)
		return false;
	c_item_t *model = get_anim_model();
	if (!model)
		return false;
	if (cur_anim) {
		fade.active = false;
		skmod_set_anim_parm(model, cur_anim, 2, 1.0f);
		skmod_remove_anim(model, cur_anim);
		cur_anim = 0;
	}
	anim_desc = anims->get_anim(id, variant);
	if (anim_desc && anim_desc->anim) {
		cur_anim = skmod_add_animation(model, anim_desc->anim);
		if (priority >= 0.0f)
			skmod_anim_priority(model, cur_anim, priority);
		else
			skmod_anim_priority(model, cur_anim, anim_desc->priority);
		skmod_set_anim_parm(model, cur_anim, 5, anim_desc->ease_in);
		skmod_set_anim_parm(model, cur_anim, 6, anim_desc->ease_in_time);
		if (a4 >= 0.0f)
			skmod_set_anim_parm(model, cur_anim, 7, a4);
		else
			skmod_set_anim_parm(model, cur_anim, 7, anim_desc->ease_out);
		if (a5 >= 0.0f)
			skmod_set_anim_parm(model, cur_anim, 8, a5);
		else
			skmod_set_anim_parm(model, cur_anim, 8, anim_desc->ease_out_time);
		skmod_set_anim_parm(model, cur_anim, 3, anim_desc->loop);
		skmod_set_anim_parm(model, cur_anim, 4, anim_desc->weight);
		skmod_set_anim_parm(model, cur_anim, 2, speed * anim_desc->speed);
		anim_end = (float)skmod_get_anim_parm(model, cur_anim, 1) - 0.05f;
		anim_stopped = false;
	}
	return true;
}

float actor_weapon_e::get_anim_time_left()
{
	c_item_t *model = get_anim_model();
	float time = skmod_get_time();
	if (model && cur_anim) {
		float left = skmod_get_anim_parm(model, cur_anim, 1) - time;
		return left > 0.0f ? left : 0.0f;
	}
	return 0.0f;
}

void actor_weapon_e::pause_weapon_anim()
{
	if (anim_stopped != true && anims) {
		c_item_t *model = get_anim_model();
		if (model && cur_anim) {
			skmod_set_anim_parm(model, cur_anim, 2, 0.0f);
			anim_stopped = true;
		}
	}
}

void actor_weapon_e::fade_weapon_anim(float time, bool keep_status)
{
	if (anims) {
		c_item_t *model = get_anim_model();
		if (model && cur_anim) {
			skmod_set_anim_parm(model, cur_anim, 2, 0.0f);
			fade.active = true;
			fade.time = time;
			fade.left = time;
			fade.keep_status = keep_status;
		}
	}
}

c_item_t *actor_weapon_e::get_anim_model()
{
	if (owner && owner->type & 2 && owner->type_user & 2)
		return ((actor_model_e *)owner)->model_inst;
	return 0;
}

void actor_weapon_e::load_weapon_anims(anim_set_t *set, const char *section)
{
	anims = set;
	anims->load("scripts/weap/weapons.def", section, WPS_COUNT);
}

void actor_weapon_e::start_weapon_timer(float delay, int id)
{
	int i = find_free_timer();
	if (i != -1) {
		timers[i].active = true;
		timers[i].time = skmod_get_time() + delay;
		timers[i].id = id;
	}
}

int actor_weapon_e::find_free_timer()
{
	for (int i = 0; i < 5; i++) {
		if (!timers[i].active)
			return i;
	}
	return -1;
}

void actor_weapon_e::run_weapon_timers(float time)
{
	for (int i = 0; i < 5; i++) {
		if (!timers[i].active || time < timers[i].time)
			continue;
		timers[i].active = false;
		on_weapon_timer(timers[i].id);
	}
}

void actor_weapon_e::track_projectile(actor_proj_damage_e *projectile)
{
	if (projectile && has_projectile(projectile) != true) {
		projectile->set_launch_weapon(this);
		projectiles.list.append(projectile);
	}
}

void actor_weapon_e::untrack_projectile(actor_proj_damage_e *projectile)
{
	if (projectile)
		projectiles.list.remove_ptr_try(projectile);
}

bool actor_weapon_e::has_projectile(actor_proj_damage_e *projectile)
{
	if (projectile) {
		for (projectiles.pos = projectiles.list.get_first(); projectiles.pos; projectiles.pos = projectiles.list.get_next(projectiles.pos)) {
			if (projectile == projectiles.list.get_ptr(projectiles.pos))
				return true;
		}
	}
	return false;
}

void actor_weapon_e::unlink_projectiles()
{
	for (projectiles.pos = projectiles.list.get_first(); projectiles.pos; projectiles.pos = projectiles.list.get_next(projectiles.pos))
		((actor_proj_damage_e *)projectiles.list.get_ptr(projectiles.pos))->set_launch_weapon(0);
}

actor_base_e *actor_weapon_e::get_wielder()
{
	if (!owner)
		return 0;
	return owner->type & 2 ? (actor_base_e *)owner : 0;
}

void actor_weapon_e::load_weapon_properties(const char *section)
{
	void *pos;
	c_item_t *item = mm_precache("scripts/weap/weapons.def");
	if (item) {
		def_pool_t *pool = (def_pool_t *)ci_get_mem_fix(item);
		if (pool) {
			def_obj_t *def = pool->find(section, -1);
			if (def) {
				for (const char *key = def->get_entry_first(&pos); key; key = def->get_entry_next(&pos))
					read_weapon_property(key, def);
			}
		}
		ci_unfix(item);
		ci_dec_refs(item);
	}
}

void actor_weapon_e::draw_muzzle_flash(weapon_flash_t *flash)
{
	if (flash->active && flash->shader) {
		vec3_t dir, pos, ypr;
		matrix_t m;
		int width, height;

		get_aim_direction(&dir);
		transform_flash_point(&pos, vec3_t(0.0f, 0.0f, 0.0f));
		pos += dir * 15.0f;
		mass.axial.inverse.mult_vector(&dir, dir);
		mass.axial.inverse.mult_point(&pos, pos);
		if (!flash->position_valid) {
			flash->position = pos;
			flash->position_valid = true;
		} else {
			pos = flash->position;
		}
		cartes_2_ypr(&ypr, dir);
		m = mass.axial.matrix;
		m.translate(pos);
		m.rotate(ypr);

		shader_t *shader = (shader_t *)ci_get_mem_fix(flash->shader);
		if (shader) {
			shader->layer_sizes(&width, &height);
			ci_unfix(flash->shader);
		}
		float h = height * 0.2f;
		float w = width * 0.2f;
		flash->vertices[0].set(0.0f, h, -w);
		flash->vertices[1].set(0.0f, h, w);
		flash->vertices[2].set(0.0f, -h, -w);
		flash->vertices[3].set(0.0f, h, w);
		flash->vertices[4].set(0.0f, -h, w);
		flash->vertices[5].set(0.0f, -h, -w);

		rend_push_mult(&m, &m);
		vec3_t *vertices = flash->vertices;
		vec2_t *texcoords = flash->texcoords;
		unsigned long *colors = flash->colors;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, flash->shader, 6, 0, &vertices, &colors, &texcoords, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
		if (now > flash->end_time)
			flash->active = false;
	}
}

void actor_weapon_e::precache_weapon_item(const char *path)
{
	if (path) {
		ci_dec_refs(mm_precache(path));
	}
}

void actor_weapon_e::update_weapon_pose()
{
	actor_player_e *player = game_module->get_local_player(server);

	if (player && player == owner) {
		switch (player->main_anim_state) {
		case 3:
			pose.running = true;
			pose.crouched = false;
			break;
		case 4:
			pose.running = false;
			pose.crouched = true;
			break;
		default:
			pose.running = false;
			pose.crouched = false;
			break;
		}
		switch (player->additive_state) {
		case 2:
			pose.up = true;
			break;
		default:
			pose.up = false;
			break;
		}
		if (player->current_track) {
			if (player->state_id == 6) {
				vec3_t v;
				pose.ladder = true;
				pose.ladder_left = false;
				int side = player->current_track->is_facing_track_forward(player);
				bool inside = player->current_track->get_track_angles(player, &v);
				switch (player->target_ladder->type) {
				case 0:
					if ((side && inside) || (!side && !inside)) {
						pose.ladder_left = true;
						pose.ladder_back = false;
					} else {
						pose.ladder_left = false;
						pose.ladder_back = false;
					}
					break;
				case 1:
					pose.ladder_back = true;
					break;
				case 2:
					pose.ladder_back = true;
					break;
				}
			} else {
				pose.ladder = false;
			}
		} else if (player->porkchopper) {
			pose.ladder = true;
			pose.ladder_back = false;
			if (player->mass.c_rotation[1] == 0.0f)
				pose.ladder_left = false;
			else
				pose.ladder_left = true;
		} else {
			pose.ladder = false;
		}
		if (player->monkey_bar)
			pose.swinging = true;
		else
			pose.swinging = false;
	} else {
		pose.crouched = false;
		pose.up = false;
		pose.ladder = false;
		pose.ladder_left = false;
		pose.ladder_back = false;
		pose.running = false;
		pose.swinging = false;
	}
}

void actor_weapon_e::get_wielder_velocity(vec3_t *velocity)
{
	if (owner && owner->type & 2 && owner->type_user & 2)
		*velocity = ((actor_base_e *)owner)->get_world_velocity();
	else
		velocity->set(0.0f, 0.0f, 0.0f);
}

void actor_weapon_e::disable_weapon_anims()
{
	remove_weapon_anim();
	weapon_anims_disabled = true;
}

void actor_weapon_e::remove_weapon_anim()
{
	if (anims) {
		c_item_t *model = get_anim_model();
		if (model && cur_anim) {
			fade.active = false;
			skmod_set_anim_parm(model, cur_anim, 2, 1.0f);
			skmod_remove_anim(model, cur_anim);
			cur_anim = 0;
		}
	}
}

void actor_weapon_e::request_weapon_switch()
{
	if (owner && owner->type & 2 && owner->type_user & 0x100) {
		((actor_player_e *)owner)->queue_auto_weapon_switch(this);
	}
}

void actor_weapon_e::destroy()
{
	actor_model_e::destroy();
}

void actor_weapon_e::read_weapon_property(const char *key, def_obj_t *def)
{
}
