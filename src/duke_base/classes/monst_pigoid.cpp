// Names: see the header.
// One source file in the original: the data of the headers exists once for all these classes. The name of the file is ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_pigoid_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/game_track_base_e.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/boss_porkchopper_e.h"
#include "game/gen/map_settings_e.h"
#include <stdlib.h>
#include "game/gen/monst_pigoid1_e.h"
#include "game/gen/actor_proj_bullet_e.h"
#include "game/gen/monst_pigoid2_e.h"
#include "game/gen/monst_pigoid3_e.h"

const char *classname_monst_pigoid1 = "monst_pigoid1";
const char *classname_monst_pigoid2 = "monst_pigoid2";
const char *classname_monst_pigoid3 = "monst_pigoid3";

int monst_pigoid_e::num_attacks;
monst_anim_set_t monst_pigoid_e::anims;

static inline float difference(float a, float b)
{
	return a > b ? a - b : b - a;
}

monst_pigoid_e::monst_pigoid_e()
{
	field_bdc = 0;
	monst_type = 5;
	gravity_scale = 1.0f;
	pee_gravity.set(0.0f, -200.0f, 0.0f);
	next_drop_time = 0.0f;
	notice_time = 0.0f;
	noticed = false;
	cock_sound = 0;
	fire_sound = 0;
	flash_shader = 0;
	flash = false;
	casing = 0;
	muzzle_low = -15.0f;
	muzzle_high = 10.0f;
	muzzle_y = 10.0f;
	casing_offset.set(0.0f, 0.0f, 0.0f);
	flags.can_morph = true;
	flags.gun_light = true;
	casing_side = 0.0f;
}

monst_pigoid_e::~monst_pigoid_e()
{
}

void monst_pigoid_e::init()
{
	int i;
	seat_moved = false;
	chopper = 0;
	monst_base_e::init();
	sounds.voice[MSND_IDLE].set("sounds/e01/monst/pigoid_idle.ogg", server);
	sounds.voice[MSND_IDLE].set_delay(6.0f, 14.0f);
	sounds.voice[MSND_PAIN].set("sounds/e01/monst/pigoid_pain.ogg", server);
	sounds.voice[MSND_PAIN].priority = 1;
	sounds.voice[MSND_PAIN].interval = 1.0f;
	sounds.voice[MSND_DEATH].set("sounds/e01/monst/pigoid_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	sounds.voice[MSND_NOTICE].set("sounds/e01/monst/pigoid_notice.ogg", server);
	sounds.voice[MSND_NOTICE].priority = 10000;
	sounds.voice[MSND_NOTICE].interval = 1.0f;
	cock_sound = snd_new("sounds/e01/monst/pigoid_gun-cock.ogg", 1, server);
	if (cock_sound)
		snd_distances(cock_sound, 1000.0f, 3000.0f);
	fire_sound = snd_new("sounds/e01/monst/pigoid_fire.ogg", 1, server);
	if (fire_sound)
		snd_distances(fire_sound, 1000.0f, 3000.0f);
	if (model_inst) {
		skmod_set_part_visible_by_name(model_inst, "helmet_packs", false);
		skmod_set_part_visible_by_name(model_inst, "pads_gun", false);
		skmod_set_part_visible_by_name(model_inst, "goggles_packs", false);
		skmod_set_part_visible_by_name(model_inst, "shield", false);
		if (get_classname() == classname_monst_pigoid1) {
			skmod_set_part_visible_by_name(model_inst, "shield", true);
		} else {
			skmod_set_part_visible_by_name(model_inst, "helmet_packs", true);
			skmod_set_part_visible_by_name(model_inst, "pads_gun", true);
			if (get_classname() == classname_monst_pigoid3)
				skmod_set_part_visible_by_name(model_inst, "goggles_packs", true);
		}
	}
	attach_model("Bip01 L Finger0", "weapon", "models/e01/monst/pigoid_hhammer.grn", "models/e01/monst/pigoid_hhammer.shd");
	set_alpha(1.0f);
	int count = get_anim_set()->id_count;
	for (i = 0; i < count; i++) {
		anim_desc_t *desc = get_anim_set()->get_anim(i, 0);
		bool has_special = desc && desc->special[0];
		if (has_special && stricmp(desc->special, "attack_group") == 0)
			desc->speed *= attack_speed;
	}
	map_settings_e *settings = game_module->get_map_settings(server);
	if (settings)
		gravity_scale = settings->gravity_scale * 0.01f;
	pee_gravity *= gravity_scale;
	pee.coll_matcher.reset_rules(false);
	pee.stop_matcher.reset_rules(false);
	pee.stop_matcher.deny_superset(0x100, 0x10000, false);
	pee.stop_matcher.deny_superset(0x100, 0x20000, false);
	pee.stop_matcher.accept_superset(0x100, 0, true);
	pee.set_shader("shaders/particles/pee.shd");
	pee.alloc(80, 0);
	pee.gravity = pee_gravity;
	idle_delay = 0.0f;
	aim_delay = 0.0f;
	melee_hit_delay = 0.6f;
	melee_sound_delay = 0.6f;
	flags.punch_flash = true;
	punch_flash_pos.set(0.0f, 0.0f, 70.0f);
	flash_shader = mm_precache("shaders/effects/pigcop_weapon_flash.shd");
	flash_uv[0].set(0.0f, 0.0f);
	flash_uv[1].set(1.0f, 0.0f);
	flash_uv[2].set(0.0f, 1.0f);
	flash_uv[3].set(1.0f, 0.0f);
	flash_uv[4].set(1.0f, 1.0f);
	flash_uv[5].set(0.0f, 1.0f);
	flash_colors[0] = 0;
	flash_colors[1] = 0;
	flash_colors[2] = 0;
	flash_colors[3] = 0;
	flash_colors[4] = 0;
	flash_colors[5] = 0;
	flash_vertices[0].set(0.0f, 15.0f, -15.0f);
	flash_vertices[1].set(0.0f, 15.0f, 15.0f);
	flash_vertices[2].set(0.0f, -15.0f, -15.0f);
	flash_vertices[3].set(0.0f, 15.0f, 15.0f);
	flash_vertices[4].set(0.0f, -15.0f, 15.0f);
	flash_vertices[5].set(0.0f, -15.0f, -15.0f);
	flash_position_high.set(-13.0f, 8.0f, 46.0f);
	flash_position_low.set(-13.0f, -15.0f, 38.0f);
	muzzle_low *= scale;
	muzzle_high *= get_scale();
	casing = (actor_debris_e *)game_module->spawn_unsaved_entity(server, classname_actor_debris, 0);
	casing->set_name("casingdebris");
	casing->set_value("auto_reset", "true");
	casing->set_value("number_of_uses", "0");
	casing->set_value("type", "3");
	casing->set_value("start_active", "false");
	casing->set_debris_value("force_multiplier", 1.0f);
	casing->set_debris_value("amount_min", 1.0f);
	casing->set_debris_value("amount_max", 1.0f);
	casing->set_debris_value("scale_min", 1.0f);
	casing->set_debris_value("scale_max", 1.0f);
	casing->set_debris_value("flare_deg", 0.0f);
	casing->particles.sprite_width = 0.2f;
	casing->particles.sprite_height = 0.1f;
	casing->set_particle_shader("shaders/particles/pigoid_shell_casing.shd");
	casing->set_casing_sound("sounds/e01/other/sg_shell.ogg");
	casing->init();
	casing_offset.set(-20.0f, 23.0f, 6.0f);
	casing_side = 0.0f;
	riding = false;
	jumped = false;
	from_chopper = false;
	landed = false;
	srv_kill(server, srv_spawn_script(server, "scripts/pwrup/sbullet.sc", 0));
}

void monst_pigoid_e::destroy()
{
	pee.release();
	if (fire_sound) {
		snd_delete(fire_sound);
		fire_sound = 0;
	}
	if (cock_sound) {
		snd_delete(cock_sound);
		cock_sound = 0;
	}
	if (flash_shader)
		ci_dec_refs(flash_shader);
	flash_shader = 0;
	monst_base_e::destroy();
}

void monst_pigoid_e::think()
{
	monst_base_e::think();
	if (!flags.alert)
		attacks.select(++num_attacks & 3);
	if (anim == 1 && (rand() & 0x1ffff) == 1)
		state = 4;
}

void monst_pigoid_e::send_animation_state()
{
	monst_base_e::send_animation_state();
}

void monst_pigoid_e::c_handler()
{
	if (is_suspended) {
		actor_game_fielder_e::c_handler();
		return;
	}
	float delta = (float)get_tdelta();
	if (notice_time > 0.0f) {
		noticed = true;
		notice_time -= delta;
	} else {
		noticed = false;
	}
	monst_base_e::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (flash == true)
		update_muzzle_flash();
	if (attacks.kneel)
		casing_offset = casing_offset_low;
	else
		casing_offset = casing_offset_high;
	if (flags.dead == true)
		return;
	if (anim == 9) {
		pee.origin = get_world_pos();
		pee.radius_squared = 100.0f;
		pee.update(server);
		float start = skmod_get_anim_parm(model_inst, anim_handle, 0);
		float now = skmod_get_time();
		if ((now > start + 4.6 && now < start + 7.6) || (now > start + 7.7 && now < start + 7.8) || (now > start + 7.9 && now < start + 8.0)) {
			emit_pee_drop(now);
		} else if (now > start + 8.1 && now < start + 8.2) {
			emit_pee_drop(now);
		}
	}
	if (!from_chopper && health > 0.0f && spawnscript_count <= 0) {
		set_value_size("spawnscript", 1);
		set_value("spawnscript", 0, "scripts/pwrup/sbullet.sc");
	}
	if (landed && player && !overlaps_bounds(player)) {
		landed = false;
		init_collision_rules();
		mass.stop_imatcher.reset_rules(false);
	}
}

void monst_pigoid_e::update_ai_state()
{
	switch (anim) {
	case 0:
		next_anim = 1;
		return;
	case 53:
		next_anim = 54;
		seat_moved = true;
		return;
	case 54:
		if (on_ground || jumped) {
			mass.c_rotation.set(0.0f, chopper->mass.c_rotation[1], 0.0f);
			set_transforms_dirty();
			track_enabled = false;
			next_anim = 55;
		} else {
			seat_moved = true;
		}
		return;
	case 55:
		mass.c_rotation.set(0.0f, chopper->mass.c_rotation[1], 0.0f);
		set_transforms_dirty();
		track_enabled = false;
		next_anim = 16;
		return;
	}
	if (!flags.dead)
		next_anim = 6;
	if (riding && on_ground == true && anim != 0 && anim != 1) {
		riding = false;
		jumped = false;
		track_enabled = true;
		if (current_track)
			current_track->align_actor_to_track(this);
		set_alert_time(2000.0f, true);
		state = 6;
		landed = true;
	}
	monst_base_e::update_ai_state();
}

void monst_pigoid_e::update_attack_ai()
{
	float now = server->loc_time;
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	if (flags.sees_player) {
		notice_time = 3.0f;
		noticed = true;
	}
	vec3_t target = player->get_world_pos();
	vec3_t here = get_world_pos();
	float dist = (target[0] - here[0]) * (target[0] - here[0]) + (target[2] - here[2]) * (target[2] - here[2]);
	if (anim >= 24 && anim <= 40) {
		update_ranged_sequence();
		return;
	}
	if (dist < ranged_dist * ranged_dist && dist > melee_dist * melee_dist) {
		if (now > next_attack_time)
			state = 14;
		else
			state = 3;
		update_ranged_sequence();
		return;
	}
	if (dist <= melee_dist * melee_dist) {
		if (now > next_attack_time)
			state = 15;
		else
			state = 3;
		return;
	}
	if (has_reached_point(&destination))
		set_destination(get_world_pos() + direction * 50.0f);
	state = 6;
}

void monst_pigoid_e::update_combat_fallback()
{
	monst_base_e::update_combat_fallback();
}

void monst_pigoid_e::update_ranged_sequence()
{
	switch (anim) {
	case 5:
	case 6:
		if (check_line_of_fire() == true) {
			if (attacks.kneel == true)
				next_anim = 35;
			else
				next_anim = 24;
		} else {
			attacks.next();
		}
		break;
	case 24:
		next_anim = 25;
		break;
	case 25:
		next_anim = 26;
		break;
	case 26:
	case 37:
		if ((float)server->loc_time > aim_ready_time) {
			if (!check_line_of_fire() && !(rand() & 1)) {
				next_anim = 29;
				attacks.next();
				state = 3;
			} else if (anim == 26) {
				if (attacks.burst == true)
					next_anim = 28;
				else
					next_anim = 27;
			} else if (anim == 37) {
				if (attacks.burst == true)
					next_anim = 39;
				else
					next_anim = 38;
			}
		}
		break;
	case 27:
	case 28:
		if (attacks.again == true)
			next_anim = 26;
		else
			next_anim = 29;
		break;
	case 11:
		if (check_line_of_fire() == true)
			next_anim = 35;
		else
			attacks.next();
		break;
	case 10:
	case 35:
		next_anim = 36;
		break;
	case 36:
		next_anim = 37;
		break;
	case 38:
	case 39:
		if (attacks.again == true)
			next_anim = 37;
		else
			next_anim = 40;
		break;
	default:
		if (!is_point_in_front(player->mass.r_position)) {
			flags.want_turn = true;
		} else if (flags.sees_player && check_line_of_fire() == true && !is_player_above() && !is_player_below()) {
			vec3_t target = player->get_world_pos();
			vec3_t here = get_world_pos();
			float z = target[2] - here[2], x = target[0] - here[0];
			if (x * x + z * z <= melee_dist * melee_dist) {
				state = 15;
			} else {
				if (attacks.kneel == true)
					next_anim = 35;
				else
					next_anim = 24;
			}
		} else {
			next_anim = 6;
		}
		break;
	}
}

void monst_pigoid_e::update_state_animation()
{
	if (state != 4) {
		monst_base_e::update_state_animation();
	} else {
		next_anim = 9;
	}
}

void monst_pigoid_e::update_attack_state()
{
	if (state == 15) {
		if (anim == 26) {
			next_anim = 1;
		} else {
			next_anim = 33;
		}
	}
}

void monst_pigoid_e::select_stand_anim()
{
	if (anim && state != 1) {
		if (state == 2) {
			next_anim = state;
		}
	} else {
		next_anim = 1;
	}
}

void monst_pigoid_e::select_chopper_exit_anim()
{
	if (anim >= 0 && anim <= 1) {
		next_anim = 53;
	}
}

void monst_pigoid_e::schedule_cock_sound()
{
	float delay;
	switch (anim) {
	case 10:
		delay = 0.4f;
		break;
	case 35:
		delay = 0.2f;
		break;
	default:
		delay = 0.5f;
		break;
	}
	if (attack_speed > 0.0f)
		delay /= attack_speed;
	else
		delay = 0.0f;
	schedule_event(delay, 3, 0);
}

void monst_pigoid_e::touch(colldesc_t *desc)
{
	monst_base_e::touch(desc);
	if (riding) {
		actor_game_fielder_e *other = (actor_game_fielder_e *)desc->entity;
		if (other && (other->type & 2) && ((other->type_user & 0x20) || (other->type_user & 0x100))) {
			vec3_t direction;
			if (other->mass.r_position[0] == mass.r_position[0] && other->mass.r_position[2] == mass.r_position[2]) {
				ypr_2_cartes(&direction, other->mass.c_rotation);
			} else {
				vec3_t pos = mass.r_position;
				other->current_track->project_point_to_track(&pos);
				direction = pos - other->mass.r_position;
			}
			direction[1] += 50.0f;
			direction[0] += direction[0] < 0.0f ? -60.0f : 60.0f;
			direction.normalize_fast();
			if (other->current_track) {
				actor_game_fielder_e probe;
				cartes_2_ypr(&probe.mass.c_rotation, direction);
				probe.mass.r_position = mass.r_position;
				other->current_track->align_actor_to_track(&probe);
				ypr_2_cartes(&direction, probe.mass.c_rotation);
			}
			start_knockback(direction, 400);
			jumped = true;
		}
	}
}

void monst_pigoid_e::physics()
{
	if (state == 19) {
		object_e::physics();
		switch (anim) {
		case 53:
			break;
		case 54:
			if (mass.physics && !mass.steady && !gravity_disabled && !on_ground) {
				vec3_t force;
				game_module->get_gravity_force(this, &force);
				force *= 0.5f;
				force_insert(force, server->loc_tdelta);
			}
			break;
		default:
			apply_gravity();
			break;
		}
	} else {
		actor_game_fielder_e::physics();
	}
}

void monst_pigoid_e::on_anim_start(int anim)
{
	monst_event_t data;
	switch (anim) {
	case 24:
	case 35:
		schedule_cock_sound();
		break;
	case 10:
		schedule_cock_sound();
		if (!(server->flags & 8))
			set_height_scale(0.6f);
		break;
	case 26:
	case 37:
		aim_ready_time = (float)server->loc_time + aim_delay;
		break;
	case 27:
	case 28:
		data.flag = true;
		muzzle_y = muzzle_high;
		schedule_event(0.1f, 4, &data);
		break;
	case 38:
	case 39:
		muzzle_y = muzzle_low;
		data.flag = false;
		schedule_event(0.1f, 4, &data);
		break;
	default:
		monst_base_e::on_anim_start(anim);
		break;
	}
}

bool monst_pigoid_e::try_stand_up()
{
	monst_event_t data;
	data.position[0] = 1.0f;
	schedule_event(0.2f, 8, &data);
	return true;
}

bool monst_pigoid_e::try_crouch()
{
	monst_event_t data;
	data.position[0] = 0.6f;
	schedule_event(0.5f, 8, &data);
	return true;
}

bool monst_pigoid_e::can_play_hurt_anim()
{
	switch (anim) {
	case 10:
	case 35:
	case 37:
	case 38:
	case 39:
	case 40:
		return false;
	}
	return monst_base_e::can_play_hurt_anim();
}

void monst_pigoid_e::store_user_state(void *file)
{
	int version = 1;
	double now = server->loc_time;
	float time;
	vfs_write(file, &version, sizeof(version));
	float t = now;
	time = next_drop_time - t;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &attacks.shots, sizeof(attacks.shots));
	vfs_write(file, &attacks.burst, sizeof(attacks.burst));
	vfs_write(file, &attacks.kneel, sizeof(attacks.kneel));
	vfs_write(file, &attacks.again, sizeof(attacks.again));
	vfs_write(file, &attacks.count, sizeof(attacks.count));
	vfs_write(file, &attacks.current, sizeof(attacks.current));
	vfs_write(file, &muzzle_y, sizeof(muzzle_y));
	vfs_write(file, &notice_time, sizeof(notice_time));
	vfs_write(file, &noticed, sizeof(noticed));
	monst_base_e::store_user_state(file);
}

void monst_pigoid_e::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &next_drop_time, sizeof(next_drop_time));
	vfs_read(file, &attacks.shots, sizeof(attacks.shots));
	vfs_read(file, &attacks.burst, sizeof(attacks.burst));
	vfs_read(file, &attacks.kneel, sizeof(attacks.kneel));
	vfs_read(file, &attacks.again, sizeof(attacks.again));
	vfs_read(file, &attacks.count, sizeof(attacks.count));
	vfs_read(file, &attacks.current, sizeof(attacks.current));
	vfs_read(file, &muzzle_y, sizeof(muzzle_y));
	vfs_read(file, &notice_time, sizeof(notice_time));
	vfs_read(file, &noticed, sizeof(noticed));
	monst_base_e::restore_user_state(file);
}

void monst_pigoid_e::finish_restore()
{
	next_drop_time += (float)server->loc_time;
	monst_base_e::finish_restore();
}

bool monst_pigoid_e::check_line_of_fire()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	vec3_t from = get_world_pos();
	if (attacks.kneel == true)
		from[1] += muzzle_low;
	else
		from[1] += muzzle_high;
	vec3_t to = from + direction * 1000.0f;
	tmatcher_t stop, coll;
	stop.reset_rules(false);
	stop.deny_superset(0x100, 0x10000, false);
	stop.deny_superset(0x100, 0x20000, false);
	stop.accept_superset(0x100, 0, true);
	coll.deny_superset(2, 0x40, false);
	stop.deny_ptr(this);
	coll.reset_rules(false);
	coll.deny_superset(2, 0x40, false);
	coll.accept_superset(2, 0, true);
	coll.deny_ptr(this);
	vec3_t hit;
	phys_ray_collide(server, from, to, &hit, &stop, &coll);
	colldesc_t *desc = 0;
	entity_t *entity = 0;
	const vdatalist_t *list = phys_collide_history(server);
	const vdatalist_t::node_t *pos = list->get_first();
	if (pos) {
		desc = (colldesc_t *)vdatalist_t::get_data(pos);
		if (desc)
			entity = desc->entity;
	}
	int last = 0;
	float limit = 0.0f;
	hit_count = 0;
	while (entity) {
		float dist = (desc->local_pos - from).length_squared();
		if (hit_count < 3) {
			hits[hit_count].desc = desc;
			hits[hit_count].entity = entity;
			hits[hit_count].distance = dist;
			if (hit_count == 0) {
				limit = dist;
			} else if (dist < limit) {
				last = hit_count;
				limit = dist;
			}
			hit_count++;
		} else if (dist < limit) {
			hits[last].desc = desc;
			hits[last].entity = entity;
			hits[last].distance = dist;
			limit = dist;
		}
		pos = list->get_next(pos);
		if (!pos)
			break;
		desc = (colldesc_t *)vdatalist_t::get_data(pos);
		if (!desc)
			break;
		entity = desc->entity;
	}
	if (hit_count >= 2)
		qsort(hits, hit_count, sizeof(bullet_hit_t), compare_hits);
	if (hit_count >= 1 && (hits[0].entity->type & 2) && (hits[0].entity->type_user & 0x20))
		return false;
	return true;
}

void monst_pigoid_e::receive_alert(const monst_alert_t *alert)
{
	monst_base_e::receive_alert(alert);
}

bool monst_pigoid_e::vf_214()
{
	if (anim == 0)
		return true;
	if (anim == 1)
		return true;
	if (anim == 9)
		return true;
	if (anim == 13)
		return true;
	bool last = anim == 15;
	return last;
}

void monst_pigoid_e::emit_pee_drop(float now)
{
	float time = server->loc_time;
	if (time < next_drop_time)
		return;
	next_drop_time = time + 0.1f;
	vec3_t pos;
	pos = mass.r_position;
	pos[1] -= 4.0f;
	vec3_t velocity;
	ypr_2_cartes(&velocity, mass.c_rotation);
	velocity = velocity.rotate_delta(vec3_t(0.0f, -90.0f, 0.0f));
	velocity.normalize();
	velocity *= 100.0f;
	float middle = (float)skmod_get_anim_parm(model_inst, anim_handle, 0) + 6.1f;
	float force = 1.5f - difference(middle, now);
	if (force < 0.0f)
		force = 0.0f;
	if (force > 0.75)
		force = 0.75f;
	velocity *= force;
	psys_particle_t *p = pee.add_particle();
	if (p) {
		p->pos = pos;
		p->velocity = velocity;
		p->life = 2.0f;
		p->size = (rand() % 500) * 0.001f + 1.0f;
		p->shrink = 0.0f;
		p->gravity = true;
		p->additive = 0;
		p->alpha = 1.0f;
		p->collision = PSYS_COLLIDE_SPLASH;
		p->ground_state = 1;
		p->is_trail = 0;
		p->fade = 1.0f / p->life;
	}
}

void monst_pigoid_e::pre_draw()
{
	actor_game_fielder_e::pre_draw();
	if (chopper && seat_moved) {
		chopper->update_transforms();
		align_to_chopper_seat();
		seat_moved = false;
	}
}

void monst_pigoid_e::draw(const vec3_t &camera)
{
	monst_base_e::draw(camera);
	if (anim == 9)
		pee.draw(camera, true);
	if (flash == true)
		draw_muzzle_flash();
}

void monst_pigoid_e::update_muzzle_flash()
{
	flash_alpha -= (float)server->loc_tdelta * flash_rate;
	if (flash_alpha < 0.0f) {
		flash = false;
		return;
	}
	int i = (int)(flash_alpha * 255.0f);
	unsigned long color = 0xff << 24 | i << 8 | i;
	flash_colors[0] = color;
	flash_colors[1] = color;
	flash_colors[2] = color;
	flash_colors[3] = color;
	flash_colors[4] = color;
	flash_colors[5] = color;
}

void monst_pigoid_e::draw_muzzle_flash()
{
	if (flash_shader) {
		matrix_t m;
		m.unify();
		vec3_t position = flash_position;
		m.translate(position);
		m = m * mass.axial.matrix;
		rend_push_mult(&m, &m);
		vec3_t *vertices = flash_vertices;
		vec2_t *uv = flash_uv;
		unsigned long *colors = flash_colors;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, flash_shader, 6, 0, &vertices, &colors, &uv, 0, 0, 0, 0, 0, 0);
		rend_pop();
	}
}

void monst_pigoid_e::handle_monster_event(int event, const monst_event_t *data)
{
	if (flags.dead == true)
		return;
	switch (event) {
	case 3:
		if (cock_sound) {
			snd_position(cock_sound, get_world_pos());
			snd_play(cock_sound);
		}
		break;
	case 4:
		if (data->flag == true) {
			muzzle_y = muzzle_high;
			flash_position = flash_position_high;
		} else {
			muzzle_y = muzzle_low;
			flash_position = flash_position_low;
		}
		flash = true;
		flash_alpha = 1.0f;
		flash_rate = 5.0f;
		launch_ranged_attack();
		break;
	default:
		monst_base_e::handle_monster_event(event, data);
		break;
	}
}

void monst_pigoid_e::eject_casing()
{
	if (casing) {
		vec3_t side;
		get_firing_dir(&side);
		casing->activate.send(sid, uid, 1);
		casing->mass.r_position = mass.r_position + casing_offset;
		casing->mass.r_position += side * casing_side;
		vec3_t rotation(0.0f, 0.0f, 1.0f);
		vec3_t back = side * -1.0f;
		vec3_t turn(60.0f, -((rand() & 3) + 15.0f), 0.0f);
		rotation.rotate(turn);
		cartes_2_ypr(&turn, back);
		rotation.rotate(turn);
		cartes_2_ypr(&casing->mass.c_rotation, rotation);
		casing->casing_rotation = 0.0f;
	}
}

void monst_pigoid_e::board_chopper(boss_porkchopper_e *new_chopper)
{
	chopper = new_chopper;
	new_chopper->riders.append(this);
	gravity_disabled = false;
	always_awake = true;
	have_pre_draw = true;
	riding = true;
	from_chopper = true;
	flags.bit_30 = true;
	mass.stop_matcher.reset_rules(false);
	mass.stop_matcher.accept_superset(0x100, 0, true);
	mass.stop_matcher.accept_superset(2, 0x20, true);
	mass.stop_matcher.deny_ptr(this);
	mass.coll_matcher.reset_rules(false);
	mass.coll_matcher.accept_superset(0x100, 0, true);
	mass.coll_matcher.accept_superset(2, 0x20, true);
	mass.coll_matcher.deny_ptr(this);
	mass.coll_matcher.accept_superset(2, 0x100, true);
	mass.stop_imatcher.accept_superset(2, 0x100, true);
	if (new_chopper->player)
		current_track = new_chopper->player->current_track;
	else
		current_track = 0;
	state = 19;
	next_anim = 53;
	update_animation();
	align_to_chopper_seat();
}

void monst_pigoid_e::align_to_chopper_seat()
{
	track_enabled = false;
	if (chopper) {
		bool first = true;
		float best = 999999.0f;
		matrix_t seat;
		vec3_t v;
		vec3_t pos = get_world_pos();
		chopper->mass.axial.inverse.mult_point(&pos);
		for (int i = 0; i < chopper->seat_count; i++) {
			matrix_t m;
			chopper->get_seat(i, &v, &m);
			if (first == true || pos.dist_squared(v) < best) {
				seat = m;
				first = false;
				best = pos.dist_squared(v);
			}
		}
		if (first == true)
			return;
		if (anim != 54) {
			v.set(6.0f, -34.0f, 41.0f);
			seat.mult_point(&v);
			chopper->mass.axial.matrix.mult_point(&v);
			mass.r_position = v;
			mass.c_rotation.set(0.0f, chopper->mass.c_rotation[1] - 90.0f, 0.0f);
		} else {
			v.set(6.0f, 28.0f, 0.0f);
			seat.mult_point(&v);
			chopper->mass.axial.matrix.mult_point(&v);
			vec3_t to = get_world_pos();
			to[0] = v[0];
			to[2] = v[2];
			mass.r_position = to;
			mass.c_rotation.set(0.0f, chopper->mass.c_rotation[1] - 90.0f, 0.0f);
		}
		set_transforms_dirty();
	}
}

void monst_pigoid_e::handle_death(bool gib, bool in_front, int chance, int type)
{
	if (chopper && !flags.dead) {
		chopper->rider_count--;
		game_module->set_boss_bar_value(chopper->rider_count);
	}
	monst_base_e::handle_death(gib, in_front, chance, type);
}

void monst_pigoid_e::remove_corpse()
{
	if (chopper) {
		vptrlist_t *riders = &chopper->riders;
		riders->remove_pos(riders->find_ptr(this, 0));
		if (chopper->pig_fall_sound_source == this)
			chopper->pig_fall_sound_source = 0;
		chopper = 0;
	}
	monst_base_e::remove_corpse();
}

void monst_pigoid_e::update_passive_ai()
{
	monst_base_e::update_passive_ai();
}

void monst_pigoid1_e::init()
{
	monst_pigoid_e::init();
	attacks.count = 6;
	attacks.list[0].kneel = false;
	attacks.list[1].kneel = false;
	attacks.list[2].kneel = false;
	attacks.list[3].kneel = false;
	attacks.list[4].kneel = false;
	attacks.list[5].kneel = false;
	casing_offset_high.set(-23.0f, 5.0f, -10.0f);
	casing_offset_low.set(-16.0f, -15.0f, -10.0f);
}

void monst_pigoid1_e::launch_ranged_attack()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)game_module->spawn_unsaved_entity(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		bullet->damage = damage_ranged;
		bullet->mass.r_position = get_world_pos();
		bullet->mass.r_position[1] += muzzle_y;
		bullet->mass.position_velocity = direction * 2000.0f;
		bullet->set_projectile_property("clip_to_frustrum", 0.0f);
		bullet->ignore_contact(this, 10.0f, true, false);
		gun_light->state = 1;
		gun_light->time = (float)get_time() + 0.05f;
		gun_light->position.set(0.0f, 0.0f, 50.0f);
		mass.axial.matrix.mult_vector(&gun_light->position, gun_light->position);
		gun_light->position += bullet->mass.r_position;
	}
	eject_casing();
	attacks.next();
	if (attacks.kneel == true)
		state = 11;
	else
		state = 3;
	if (fire_sound) {
		snd_position(fire_sound, get_world_pos());
		snd_play(fire_sound);
	}
}

void monst_pigoid2_e::init()
{
	monst_pigoid_e::init();
	attacks.count = 6;
	attacks.list[0].kneel = true;
	attacks.list[1].kneel = false;
	attacks.list[2].kneel = true;
	attacks.list[3].kneel = false;
	attacks.list[4].kneel = true;
	attacks.list[5].kneel = true;
	attacks.list[6].kneel = false;
	attacks.list[7].kneel = false;
	casing_offset_high.set(-25.76f, 5.6f, -11.2f);
	casing_offset_low.set(-17.92f, -16.8f, -11.2f);
	flash_vertices[0].set(0.0f, 18.0f, -18.0f);
	flash_vertices[1].set(0.0f, 18.0f, 18.0f);
	flash_vertices[2].set(0.0f, -18.0f, -18.0f);
	flash_vertices[3].set(0.0f, 18.0f, 18.0f);
	flash_vertices[4].set(0.0f, -18.0f, 18.0f);
	flash_vertices[5].set(0.0f, -18.0f, -18.0f);
	flash_position_high[2] = 53.0f;
	flash_position_low[2] = 43.0f;
}

void monst_pigoid2_e::launch_ranged_attack()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)game_module->spawn_unsaved_entity(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		bullet->damage = damage_ranged;
		bullet->mass.r_position = get_world_pos();
		bullet->mass.r_position[1] += muzzle_y;
		bullet->mass.position_velocity = direction * 2000.0f;
		bullet->set_projectile_property("clip_to_frustrum", 0.0f);
		bullet->ignore_contact(this, 10.0f, true, false);
		bullet->decal_count = 4;
		gun_light->state = 1;
		gun_light->time = (float)get_time() + 0.05f;
		gun_light->position.set(0.0f, 0.0f, 50.0f);
		mass.axial.matrix.mult_vector(&gun_light->position, gun_light->position);
		gun_light->position += bullet->mass.r_position;
	}
	eject_casing();
	attacks.next();
	if (attacks.kneel == true)
		state = 11;
	else
		state = 3;
	if (fire_sound) {
		snd_position(fire_sound, get_world_pos());
		snd_play(fire_sound);
	}
}

void monst_pigoid3_e::init()
{
	monst_pigoid_e::init();
	attacks.count = 9;
	attacks.list[0].kneel = false;
	attacks.list[1].kneel = true;
	attacks.list[2].kneel = false;
	attacks.list[3].kneel = false;
	attacks.list[4].kneel = false;
	attacks.list[5].kneel = true;
	attacks.list[6].kneel = false;
	attacks.list[7].kneel = true;
	attacks.list[8].kneel = false;
	attacks.list[0].shots = 3;
	attacks.list[1].shots = 3;
	attacks.list[2].shots = 6;
	attacks.list[3].shots = 3;
	attacks.list[4].shots = 3;
	attacks.list[5].shots = 3;
	attacks.list[6].shots = 6;
	attacks.list[7].shots = 3;
	attacks.list[8].shots = 3;
	casing_offset_high.set(-28.75f, 6.25f, -12.5f);
	casing_offset_low.set(-20.0f, -18.75f, -12.5f);
	flash_vertices[0].set(0.0f, 23.0f, -23.0f);
	flash_vertices[1].set(0.0f, 23.0f, 23.0f);
	flash_vertices[2].set(0.0f, -23.0f, -23.0f);
	flash_vertices[3].set(0.0f, 23.0f, 23.0f);
	flash_vertices[4].set(0.0f, -23.0f, 23.0f);
	flash_vertices[5].set(0.0f, -23.0f, -23.0f);
	flash_position_high[2] = 80.0f;
	flash_position_low[2] = 62.0f;
}

void monst_pigoid3_e::launch_ranged_attack()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)game_module->spawn_unsaved_entity(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		bullet->damage = damage_ranged;
		bullet->mass.r_position = get_world_pos();
		bullet->mass.r_position[1] += muzzle_y;
		bullet->mass.position_velocity = direction * 2000.0f;
		bullet->set_projectile_property("clip_to_frustrum", 0.0f);
		bullet->ignore_contact(this, 10.0f, true, false);
		gun_light->state = 1;
		gun_light->time = (float)get_time() + 0.05f;
		gun_light->position.set(0.0f, 0.0f, 50.0f);
		mass.axial.matrix.mult_vector(&gun_light->position, gun_light->position);
		gun_light->position += bullet->mass.r_position;
	}
	eject_casing();
	if (fire_sound) {
		snd_position(fire_sound, get_world_pos());
		snd_play(fire_sound);
	}
	attacks.next();
	if (attacks.kneel == true)
		state = 11;
	else
		state = 3;
}
