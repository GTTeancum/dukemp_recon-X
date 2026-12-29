// Names: see the header.
// One source file in the original: the data of the headers exists once for all these classes. The name of the file is ours.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_femech_e.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_projectile_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/free_light_e.h"
#include "game/gen/monst_femech1_e.h"
#include "game/gen/monst_femech2_e.h"
#include "game/gen/monst_femech3_e.h"
#include "game/gen/monst_ground_e.h"
#include "game/gen/monst_femechB_e.h"

extern const char *classname_actor_proj_fm_bolt2;

const char *classname_monst_femech1 = "monst_femech1";
const char *classname_monst_femech2 = "monst_femech2";
const char *classname_monst_femech3 = "monst_femech3";
const char *classname_monst_femechB = "monst_femechB";

monst_anim_set_t monst_femech_e::anims;

monst_femech_e::monst_femech_e()
{
	monst_type = 10;
	flags.can_hyper = true;
	field_bdc = 0;
	attack_sound = 0;
	notice_time = 0.0f;
	noticed = false;
	run_chance = 100;
	flash_shader = 0;
	explosion_part = 0.0f;
	step_sounds[0] = 0;
	step_sounds[1] = 0;
	melee_damage_type = 1;
}

monst_femech_e::~monst_femech_e()
{
}

void monst_femech_e::init()
{
	int i;
	monst_base_e::init();
	shadow_width = scale * 0.6f;
	if (model_inst) {
		if (get_classname() == classname_monst_femech3 || get_classname() == classname_monst_femechB) {
			skmod_set_part_visible_by_name(model_inst, "leg_internal", false);
			skmod_set_part_visible_by_name(model_inst, "femech1_hair", false);
		} else {
			skmod_set_part_visible_by_name(model_inst, "leg_internal", false);
		}
	}
	flags.explodes = true;
	sounds.voice[MSND_IDLE].set("sounds/e01/monst/femmech_ambient.ogg", server);
	sounds.voice[MSND_IDLE].set_delay(6.0f, 14.0f);
	if (rand() % 4 > 0) {
		char name[64];
		sprintf(name, "sounds/e01/voice/fm_taunt%d.ogg", rand() % 6 + 1);
		sounds.voice[MSND_NOTICE].set(name, server, 0);
		sounds.voice[MSND_NOTICE].priority = 10000;
		sounds.voice[MSND_NOTICE].interval = 1.0f;
	}
	sounds.voice[MSND_PAIN].set("sounds/e01/monst/femmech_pain.ogg", server);
	sounds.voice[MSND_PAIN].priority = 1;
	sounds.voice[MSND_PAIN].interval = 1.0f;
	sounds.voice[MSND_DEATH].set("sounds/e01/monst/femmech_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	attack_sound = snd_new("sounds/e01/monst/femmech_attack.ogg", 1, server);
	if (attack_sound)
		snd_distances(attack_sound, 1000.0f, 3000.0f);
	for (i = 0; i < 3; i++) {
		electric_finger_t *bolt = &bolts[i];
		bolt->fixed_end = true;
		bolt->width = 6.0f;
		bolt->init(20);
		bolt->ignore(this, 0.2f, true, true);
		bolt->active = false;
	}
	flash = false;
	flash_shader = mm_precache("shaders/particles/electric_finger_flash.shd");
	flash_vertices[0].set(-20.0f, 20.0f, 0.0f);
	flash_vertices[1].set(20.0f, 20.0f, 0.0f);
	flash_vertices[2].set(-20.0f, -20.0f, 0.0f);
	flash_vertices[3].set(20.0f, 20.0f, 0.0f);
	flash_vertices[4].set(20.0f, -20.0f, 0.0f);
	flash_vertices[5].set(-20.0f, -20.0f, 0.0f);
	flash_uv[0].set(0.0f, 0.0f);
	flash_uv[1].set(1.0f, 0.0f);
	flash_uv[2].set(0.0f, 1.0f);
	flash_uv[3].set(1.0f, 0.0f);
	flash_uv[4].set(1.0f, 1.0f);
	flash_uv[5].set(0.0f, 1.0f);
	flash_colors[0] = 0xffffffff;
	flash_colors[1] = 0xffffffff;
	flash_colors[2] = 0xffffffff;
	flash_colors[3] = 0xffffffff;
	flash_colors[4] = 0xffffffff;
	flash_colors[5] = 0xffffffff;
	sparks.coll_matcher.reset_rules(false);
	sparks.stop_matcher.reset_rules(false);
	sparks.stop_matcher.deny_superset(0x100, 0x10000, false);
	sparks.stop_matcher.deny_superset(0x100, 0x20000, false);
	sparks.stop_matcher.accept_superset(0x100, 0, true);
	sparks.set_shader("shaders/particles/spark.shd");
	sparks.alloc(30, 0);
	sparks.gravity.set(0.0f, -300.0f, 0.0f);
	step_sounds[0] = snd_new("sounds/e01/monst/femmech_walk01.ogg", 1, server);
	step_sounds[1] = snd_new("sounds/e01/monst/femmech_walk02.ogg", 1, server);
	step_time = 0.0f;
	step_count = 0;
	set_height_scale(0.71f);
}

void monst_femech_e::destroy()
{
	int i;
	monst_base_e::destroy();
	if (step_sounds[0]) {
		snd_delete(step_sounds[0]);
		step_sounds[0] = 0;
	}
	if (step_sounds[1]) {
		snd_delete(step_sounds[1]);
		step_sounds[1] = 0;
	}
	if (attack_sound) {
		snd_delete(attack_sound);
		attack_sound = 0;
	}
	for (i = 0; i < 3; i++)
		bolts[i].release();
	if (flash_shader)
		ci_dec_refs(flash_shader);
	flash_shader = 0;
	sparks.release();
}

void monst_femech_e::c_handler()
{
	if (is_suspended) {
		actor_game_fielder_e::c_handler();
		return;
	}
	update_footsteps();
	update_hyper_particles();
	float delta = get_tdelta();
	if (notice_time > 0.0f) {
		noticed = true;
		notice_time -= delta;
	} else {
		noticed = false;
	}
	monst_base_e::c_handler();
	if (pending_signal != SIG_term && model_inst) {
		update_whip_bolts();
		if (flash == true)
			update_muzzle_flash();
		sparks.update(server);
		if (get_height_scale() > 0.71f)
			set_height_scale(0.71f);
	}
}

void monst_femech_e::update_ai_state()
{
	monst_base_e::update_ai_state();
	if (anim == 19) {
		if (taunt_end_time == 0.0f || (taunt_end_time != 0.0f && (float)server->loc_time > taunt_end_time)) {
			state = 6;
			taunt_end_time = 0.0f;
		}
	} else if (state != 10) {
		taunt_end_time = 0.0f;
	}
}

void monst_femech_e::update_attack_ai()
{
	float now = server->loc_time;
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	if (flags.sees_player) {
		notice_time = 5.0f;
		noticed = true;
	}
	vec3_t target = player->mass.r_position;
	vec3_t here = mass.r_position;
	float dist = (target[0] - here[0]) * (target[0] - here[0]) + (target[2] - here[2]) * (target[2] - here[2]);
	if (dist <= melee_dist * melee_dist) {
		if (((anim < 24 || anim > 40) && now > next_attack_time && !player->has_burn_effect()) || (anim >= 15 && anim <= 16))
			state = 15;
		else
			state = 3;
		return;
	}
	if (has_reached_point(&destination))
		set_destination(mass.r_position + direction * 50.0f);
	if (state != 6 && state != 10) {
		if (is_player_outside_melee_range())
			state = (rand() & 0x7f) < run_chance ? 10 : 6;
		else
			state = 6;
	}
}

void monst_femech_e::update_combat_fallback()
{
	if (noticed)
		monst_base_e::update_combat_fallback();
	else
		monst_base_e::update_combat_fallback();
}

void monst_femech_e::update_state_animation()
{
	if (state != 10) {
		monst_base_e::update_state_animation();
	} else {
		next_anim = 19;
	}
}

bool monst_femech_e::is_player_outside_melee_range()
{
	vec3_t here = get_world_pos();
	vec3_t target = player->get_world_pos();
	return (here[0] - target[0]) * (here[0] - target[0]) + (here[2] - target[2]) * (here[2] - target[2]) > melee_dist * melee_dist;
}

void monst_femech_e::launch_ranged_attack()
{
	vec3_t muzzle(0.0f, scale * -30.0f, scale * 115.0f);
	matrix_t m;
	m.unify();
	m.rotate(mass.c_rotation);
	m.mult_point(&muzzle);
	muzzle += get_world_pos();
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	actor_projectile_e *bolt = (actor_projectile_e *)srv_spawn_entity(server, classname_actor_proj_fm_bolt2, 0);
	if (bolt) {
		bolt->init();
		bolt->damage = damage_ranged;
		bolt->mass.r_position = muzzle;
		bolt->mass.position_velocity = direction * 500.0f;
		bolt->ignore_contact(this, 0.5f, true, false);
		gun_light->state = 1;
		gun_light->time = (float)server->loc_time + 0.05f;
		gun_light->position = bolt->mass.r_position;
	}
}

void monst_femech_e::strike_melee()
{
	tmatcher_t matcher;
	vec3_t size = mass.dimensions;
	vec3_t from = get_world_pos();
	vec3_t to;
	mass.axial.matrix.mult_vector(&to, vec3_t(0.0f, 0.0f, 1.0f));
	to *= melee_dist;
	to += from;
	matcher.reset_rules(false);
	matcher.accept_superset(2, 0, true);
	matcher.deny_superset(2, 0x400, false);
	matcher.deny_ptr(this);
	size[1] -= 25.0f;
	vec3_t hit;
	if (phys_bound_collide(server, from, to, size, &hit, &matcher, &matcher)) {
		const vdatalist_t *list = phys_collide_history(server);
		if (list) {
			for (const vdatalist_t::node_t *pos = list->get_first(); pos; pos = list->get_next(pos)) {
				colldesc_t *desc = (colldesc_t *)vdatalist_t::get_data(pos);
				if (!desc)
					continue;
				actor_base_e *object = (actor_base_e *)desc->entity;
				if (object->type & 2)
					object->take_damage(melee_damage_type, damage_melee, to - from, this, this);
				else
					object->damage(this, 50.0f);
			}
		}
	}
}

void monst_femech_e::handle_death(bool gib, bool in_front, int chance, int type)
{
	monst_base_e::handle_death(gib, in_front, chance, type);
	for (int i = 0; i < 3; i++)
		bolts[i].active = false;
}

void monst_femech_e::gib_body(bool gib)
{
	if (!flags.gibbed && death_type != 3 && (gib || !(health > -30.0f))) {
		flags.gibbed = true;
		explode_on_gib();
		mass.physics = false;
	}
}

void monst_femech_e::explode_on_gib()
{
	float amount = 1.0f - explosion_part;
	draw_enabled = false;
	entity_t *explo = game_module->spawn_unsaved_entity(server, classname_actor_explo, 0);
	if (explo) {
		explo->set_value("explosion_type", "1");
		explo->set_value("damage_amount", "40");
		explo->init();
		((object_e *)explo)->mass.r_position = mass.r_position;
	}
	actor_debris_e *debris = (actor_debris_e *)game_module->spawn_unsaved_entity(server, classname_actor_debris, 0);
	if (debris) {
		debris->set_debris_type("robot");
		debris->set_debris_value("force_multiplier", 3.0f);
		amount *= 50.0f;
		debris->set_debris_value("amount_min", amount);
		debris->set_debris_value("amount_max", amount);
		debris->set_debris_value("scale_min", scale * 0.3f);
		debris->set_debris_value("scale_max", scale * 0.9f);
		debris->set_debris_value("flare_deg", 180.0f);
		debris->mass.r_position = mass.r_position;
		debris->init();
	}
	corpse_remove_frames = 1;
}

void monst_femech_e::on_anim_start(int anim)
{
	switch (anim) {
	case 27:
	case 33:
		if (attack_sound) {
			snd_position(attack_sound, get_world_pos());
			snd_play(attack_sound);
		}
		break;
	case 19:
		if (taunt_end_time == 0.0f)
			taunt_end_time = (float)server->loc_time + 1.0f;
		break;
	}
	monst_base_e::on_anim_start(anim);
}

bool monst_femech_e::try_stand_up()
{
	float old = get_height_scale();
	set_height_scale(0.71f);
	if (get_height_scale() != 0.71f) {
		set_height_scale(old);
		return false;
	}
	return true;
}

bool monst_femech_e::try_crouch()
{
	float old = get_height_scale();
	set_height_scale(0.41f);
	if (get_height_scale() != 0.41f) {
		set_height_scale(old);
		return false;
	}
	return true;
}

void monst_femech_e::store_user_state(void *file)
{
	int version = 1;
	float now = server->loc_time;
	vfs_write(file, &version, sizeof(version));
	float time = step_time - now;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &step_count, sizeof(step_count));
	vfs_write(file, &notice_time, sizeof(notice_time));
	vfs_write(file, &noticed, sizeof(noticed));
	if (taunt_end_time != 0.0f) {
		time = taunt_end_time - now;
		vfs_write(file, &time, sizeof(time));
	} else {
		vfs_write(file, &taunt_end_time, sizeof(taunt_end_time));
	}
	monst_base_e::store_user_state(file);
}

void monst_femech_e::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &step_time, sizeof(step_time));
	vfs_read(file, &step_count, sizeof(step_count));
	vfs_read(file, &notice_time, sizeof(notice_time));
	vfs_read(file, &noticed, sizeof(noticed));
	vfs_read(file, &taunt_end_time, sizeof(taunt_end_time));
	monst_base_e::restore_user_state(file);
}

void monst_femech_e::finish_restore()
{
	float now = (float)server->loc_time;
	step_time += now;
	if (taunt_end_time != 0.0f)
		taunt_end_time += now;
	monst_base_e::finish_restore();
}

void monst_femech_e::handle_monster_event(int event, const monst_event_t *data)
{
	if (flags.dead == true)
		return;
	switch (event) {
	case 5:
		start_muzzle_flash();
		break;
	case 6:
		{
			for (int i = 0; i < 3; i++)
				bolts[i].active = false;
		}
		break;
	default:
		monst_base_e::handle_monster_event(event, data);
		break;
	}
}

void monst_femech_e::draw(const vec3_t &camera)
{
	monst_base_e::draw(camera);
	for (int i = 0; i < 3; i++)
		bolts[i].draw();
	if (flash == true)
		draw_muzzle_flash();
	sparks.draw(camera, true);
	draw_hyper_particles(camera);
}

void monst_femech_e::update_footsteps()
{
	float now = server->loc_time;
	if (!on_ground)
		return;
	float delay;
	switch (state) {
	case 5:
		delay = 0.45f;
		break;
	case 6:
		delay = 0.45f;
		break;
	default:
		return;
	}
	if (step_time + delay < now) {
		int i = step_count++ & 1;
		snd_position(step_sounds[i], get_world_pos());
		snd_play(step_sounds[i]);
		step_time = now;
	}
}

void monst_femech_e::start_muzzle_flash()
{
	vec3_t muzzle(0.0f, scale * -30.0f, scale * 115.0f);
	matrix_t m;
	m.unify();
	m.rotate(mass.c_rotation);
	m.mult_point(&muzzle);
	muzzle += get_world_pos();
	flash_position = muzzle;
	flash = true;
	flash_time = 0.2f;
	flash_alpha = 1.0f;
	flash_rate = 5.0f;
	emit_muzzle_sparks(muzzle);
}

void monst_femech_e::draw_muzzle_flash()
{
	vec3_t position = flash_position;
	matrix_t m;
	m.unify();
	m.translate(position);
	if (wm_get_object) {
		object_e *view = (object_e *)wm_get_object(0);
		if (view && (view->type & 2) && (view->type_user & 0x200)) {
			vec3_t eye;
			eye = view->get_world_pos();
			vec3_t angles = position - eye;
			cartes_2_ypr(&angles, angles);
			m.rotate(angles);
		}
	}
	rend_push_mult(&m, &m);
	if (flash_shader) {
		vec3_t *vertices = flash_vertices;
		vec2_t *uv = flash_uv;
		unsigned long *colors = flash_colors;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, flash_shader, 6, 0, &vertices, &colors, &uv, 0, 0, 0, 0, 0, 0);
	}
	rend_pop();
}

void monst_femech_e::update_muzzle_flash()
{
	flash_alpha -= (float)server->loc_tdelta * flash_rate;
	if (flash_alpha < 0.0f) {
		flash = false;
		return;
	}
	int i = (int)(flash_alpha * 255.0f);
	unsigned long color = 0xff << 24 | i << 16 | i << 8 | i;
	flash_colors[0] = color;
	flash_colors[1] = color;
	flash_colors[2] = color;
	flash_colors[3] = color;
	flash_colors[4] = color;
	flash_colors[5] = color;
}

void monst_femech_e::emit_muzzle_sparks(const vec3_t &position)
{
	vec3_t tilt(90.0f, 0.0f, 0.0f);
	for (int i = 0; i < 5; i++) {
		psys_particle_t *particle = sparks.add_particle();
		if (!particle)
			break;
		particle->pos = position;
		float yaw = rand() % 101;
		yaw *= 0.01;
		yaw *= 30.0f;
		vec3_t roll(0.0f, 0.0f, (float)(rand() % 360));
		particle->velocity.set(0.0f, 0.0f, 1.0f);
		particle->velocity.rotate_yaw(yaw);
		particle->velocity.rotate(roll);
		particle->velocity.rotate(tilt);
		particle->velocity *= (rand() % 100 + 20.0f);
		particle->velocity *= 2.0f;
		particle->life = 1.0f;
		particle->shrink = 0.0f;
		particle->size = 1.0f;
		particle->alpha = 1.0f;
		particle->fade = 1.0f;
		particle->gravity = true;
		particle->additive = 2;
		particle->collision = PSYS_COLLIDE_NONE;
		particle->ground_state = 1;
		particle->is_trail = 0;
	}
}

// Stretches the three trails between neighbouring bones of the model.
void monst_femech_e::update_whip_bolts()
{
	if (!bolts[0].active)
		return;
	for (int i = 0; i < 3; i++) {
		int start_bone, end_bone;
		switch (i) {
		case 0:
			start_bone = skmod_get_bone_index(model_inst, "Box01");
			end_bone = skmod_get_bone_index(model_inst, "Box03");
			break;
		case 1:
			start_bone = skmod_get_bone_index(model_inst, "Box03");
			end_bone = skmod_get_bone_index(model_inst, "Box05");
			break;
		case 2:
			start_bone = skmod_get_bone_index(model_inst, "Box05");
			end_bone = skmod_get_bone_index(model_inst, "Box07");
			break;
		default:
			continue;
		}
		if (start_bone == -1 || end_bone == -1)
			continue;
		electric_finger_t *bolt = &bolts[i];
		vec3_t start(0.0f, 0.0f, 0.0f), end(0.0f, 0.0f, 0.0f);
		matrix_t scaling, bone;
		scaling.unify();
		scaling.scale(vec3_t(scale, scale, scale));
		skmod_get_bone_transform(model_inst, start_bone, &bone);
		bone *= scaling;
		bone.mult_point(&start);
		skmod_get_bone_transform(model_inst, end_bone, &bone);
		bone *= scaling;
		bone.mult_point(&end);
		matrix_t axial = mass.axial.matrix;
		axial.mult_point(&start);
		axial.mult_point(&end);
		bolt->start = start;
		bolt->end = end;
		bolt->update(server);
	}
}

void monst_femech_e::receive_alert(const monst_alert_t *alert)
{
	monst_base_e::receive_alert(alert);
}

void monst_femech1_e::init()
{
	monst_femech_e::init();
	ranged_dist = 1.0f;
	melee_dist = 150.0f;
	run_chance = 40;
	melee_damage_type = 1;
	explosion_part = 0.6f;
}

void monst_femech2_e::init()
{
	monst_femech_e::init();
	ranged_dist = 1.0f;
	melee_dist = 150.0f;
	run_chance = 50;
	melee_damage_type = 7;
	explosion_part = 0.3f;
	entity_t *precached = srv_spawn_entity(server, classname_actor_proj_fm_bolt2, 0);
	if (precached) {
		precached->init();
		srv_kill(server, precached);
	}
}

void monst_femech3_e::set_alpha(float alpha)
{
	if (death_type == 3) {
		monst_base_e::set_alpha(alpha);
	} else {
		set_brightness(alpha);
	}
}

void monst_femech3_e::init()
{
	flags.gun_light = true;
	monst_femech_e::init();
	gun_light->light->mass.color.set(50.0f, 50.0f, 255.0f);
	ranged_dist = 600.0f;
	melee_dist = 150.0f;
	run_chance = 65;
	idle_delay = 0.3f;
	melee_damage_type = 7;
	entity_t *precached = srv_spawn_entity(server, classname_actor_proj_fm_bolt2, 0);
	if (precached) {
		precached->init();
		srv_kill(server, precached);
	}
}

// The linker folded this copy with monst_femech3_e::on_anim_start (0x1ac50).
void monst_femech2_e::on_anim_start(int anim)
{
	if (anim == 27 || anim == 33) {
		for (int i = 0; i < 3; i++)
			bolts[i].active = true;
		schedule_event(0.6f, 6, 0);
		schedule_event(0.3f, 5, 0);
	}
	monst_femech_e::on_anim_start(anim);
}

void monst_femech3_e::on_anim_start(int anim)
{
	if (anim == 27 || anim == 33) {
		for (int i = 0; i < 3; i++)
			bolts[i].active = true;
		schedule_event(0.6f, 6, 0);
		schedule_event(0.3f, 5, 0);
	}
	monst_femech_e::on_anim_start(anim);
}

monst_femechB_e::monst_femechB_e()
{
	flags.boss = true;
	flags.dormant = true;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_femechB_e::init()
{
	monst_femech3_e::init();
}

monst_femechB_e::~monst_femechB_e()
{
}

void monst_femechB_e::destroy()
{
	monst_femech_e::destroy();
}

void monst_femechB_e::s_handler()
{
	if (flags.dormant) {
		if (activate.changed && activate.value)
			net_send_u8(0x83, true);
	} else {
		monst_base_e::s_handler();
		if (!flags.dormant)
			set_alert_time(20.0f, true);
	}
}
