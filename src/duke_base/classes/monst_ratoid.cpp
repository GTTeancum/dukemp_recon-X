// Names: see the header.
// One source file in the original: the data of the headers exists once for all these classes. The name of the file is ours.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/particles_class.h"
#include "game/menu_command.h"
#include "game/gen/monst_ratoid_e.h"
#include "game/gen/actor_projectile_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/monst_ratoid1_e.h"
#include "game/gen/monst_ratoid2_e.h"
#include <stdlib.h>
#include "game/gen/monst_ratoid3_e.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/gen/monst_ratoidB_e.h"

extern const char *classname_actor_proj_hover_grenade;
extern const char *classname_actor_proj_homing_grenade;
extern const char *classname_actor_proj_incend_grenade;

const char *classname_monst_ratoid1 = "monst_ratoid1";
const char *classname_monst_ratoid2 = "monst_ratoid2";
const char *classname_monst_ratoid3 = "monst_ratoid3";
const char *classname_monst_ratoidB = "monst_ratoidB";

monst_anim_set_t monst_ratoid_e::anims;

monst_ratoid_e::monst_ratoid_e()
{
	flags.can_morph = true;
	field_bdc = 0;
	monst_type = 6;
}

monst_ratoid_e::~monst_ratoid_e()
{
}

void monst_ratoid_e::init()
{
	monst_base_e::init();
	if (model_inst) {
		skmod_set_part_visible_by_name(model_inst, "pipebombs", false);
		skmod_set_part_visible_by_name(model_inst, "satchel", false);
		skmod_set_part_visible_by_name(model_inst, "pack", false);
		skmod_set_part_visible_by_name(model_inst, "ratoid_fur", false);
		if (get_classname() != classname_monst_ratoid1) {
			skmod_set_part_visible_by_name(model_inst, "pipebombs", true);
			skmod_set_part_visible_by_name(model_inst, "satchel", true);
			if (get_classname() == classname_monst_ratoid2)
				skmod_set_part_visible_by_name(model_inst, "ratoid_fur", true);
			else
				skmod_set_part_visible_by_name(model_inst, "pack", true);
		}
	}
	sounds.voice[MSND_IDLE].set("sounds/e03/monst/ratoid_snarl.ogg", server);
	sounds.voice[MSND_IDLE].set_delay(6.0f, 14.0f);
	sounds.voice[MSND_PAIN].set("sounds/e03/monst/ratoid_pain.ogg", server);
	sounds.voice[MSND_PAIN].priority = 1;
	sounds.voice[MSND_PAIN].interval = 1.0f;
	sounds.voice[MSND_DEATH].set("sounds/e03/monst/ratoid_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	sounds.voice[MSND_NOTICE].set("sounds/e03/monst/ratoid_notice.ogg", server);
	sounds.voice[MSND_NOTICE].priority = 10000;
	sounds.voice[MSND_NOTICE].interval = 1.0f;
	idle_delay = 0.5f;
	aim_delay = 0.0f;
	melee_hit_delay = 0.54f;
	melee_sound_delay = 0.54f;
	flags.punch_flash = true;
	punch_flash_pos.set(0.0f, 10.0f, 70.0f);
	grenade = 0;
	avoid = false;
	avoided = false;
	fleeing = false;
	fled = false;
	precache_grenades();
}

void monst_ratoid_e::destroy()
{
	if (grenade) {
		grenade->unlink_thrower(this);
	}
	monst_base_e::destroy();
}

static __inline float dist_xz_sq(const vec3_t &a, const vec3_t &b)
{
	float z = a[2] - b[2];
	float x = a[0] - b[0];
	return x * x + z * z;
}

void monst_ratoid_e::c_handler()
{
	if (is_suspended) {
		actor_game_fielder_e::c_handler();
		return;
	}
	monst_base_e::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (grenade) {
		flags.idle_pending = false;
		next_attack_time = (float)server->loc_time + 0.4f;
	}
	if ((server->flags & 8) && player && grenade && avoid && !avoided) {
		avoid = false;
		avoided = true;
		vec3_t threat, target, own;
		const vec3_t &p = grenade->get_world_pos();
		threat[0] = p[0];
		threat[2] = p[2];
		const vec3_t &q = player->get_world_pos();
		target[0] = q[0];
		target[2] = q[2];
		float dist = dist_xz_sq(threat, target);
		if (dist > 900.0f) {
			const vec3_t &r = get_world_pos();
			own[0] = r[0];
			own[2] = r[2];
			dist = sqrt_rgh(dist);
			vec3_t direction;
			ypr_2_cartes(&direction, mass.c_rotation);
			if (dist_xz_sq(own, threat) > dist_xz_sq(own, target))
				direction *= -dist;
			else
				direction *= dist;
			direction += get_world_pos();
			state = 6;
			fleeing = true;
			set_destination(direction);
		}
	}
}

void monst_ratoid_e::update_attack_ai()
{
	float now = server->loc_time;
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	if (!flags.sees_player) {
		update_combat_fallback();
		return;
	}
	if (player) {
		vec3_t target = player->mass.r_position;
		vec3_t here = mass.r_position;
		float dist = (target[0] - here[0]) * (target[0] - here[0]) + (target[2] - here[2]) * (target[2] - here[2]);
		if (dist < ranged_dist * ranged_dist && dist > melee_dist * melee_dist) {
			if (fled) {
				fleeing = false;
				fled = false;
			}
			if (fleeing) {
				if (has_reached_point(&destination) || state == 3) {
					fleeing = false;
					state = 14;
				}
			} else if ((anim < 24 || anim > 40) && now > next_attack_time) {
				state = 14;
			} else {
				state = 3;
			}
		} else if (dist <= melee_dist * melee_dist) {
			if ((anim < 24 || anim > 40) && now > next_attack_time)
				state = 15;
			else
				state = 3;
		} else {
			if (has_reached_point(&destination))
				set_destination(mass.r_position + direction * 50.0f);
			state = 6;
		}
	}
}

void monst_ratoid_e::handle_player_behind()
{
	if (fleeing) {
		if (!flags.want_turn && has_reached_point(&destination)) {
			fleeing = false;
			fled = true;
			state = 13;
			flags.arrived = true;
		}
	} else if (!fled) {
		monst_base_e::handle_player_behind();
	}
}

void monst_ratoid_e::update_combat_fallback()
{
	if (!fled) {
		monst_base_e::update_combat_fallback();
	}
}

void monst_ratoid_e::take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	monst_base_e::take_damage(type, damage, direction, source, owner);
}

void monst_ratoid_e::launch_ranged_attack()
{
	vec3_t direction(0.0f, 0.7071f, 0.7071f);
	direction.rotate(mass.c_rotation);
	actor_projectile_e *thrown = (actor_projectile_e *)spawn_grenade();
	if (thrown && (thrown->type & 2) && (thrown->type_user & 0x400)) {
		if (grenade)
			grenade->unlink_thrower(this);
		grenade = thrown;
		thrown->link_thrower(this);
		avoid = false;
		avoided = false;
		vec3_t offset(-2.0f, -35.0f, 10.0f);
		offset.rotate(mass.c_rotation);
		thrown->mass.r_position = get_world_pos() + offset;
		if (thrown->get_classname() == classname_actor_proj_hover_grenade) {
			thrown->launch_with_velocity(direction * 440.0f);
			thrown->damage = damage_ranged;
		} else if (thrown->get_classname() == classname_actor_proj_homing_grenade) {
			thrown->launch_with_velocity(direction * 440.0f);
			thrown->damage = damage_ranged;
		} else if (thrown->get_classname() == classname_actor_proj_incend_grenade) {
			thrown->launch_with_velocity(direction * 440.0f);
			thrown->damage = damage_ranged;
		}
		thrown->ignore_contact(this, 10.0f, true, true);
	}
	if (swipe_sound) {
		snd_position(swipe_sound, get_world_pos());
		snd_play(swipe_sound);
	}
}

void monst_ratoid_e::store_user_state(void *file)
{
	int version = 1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &avoid, sizeof(avoid));
	vfs_write(file, &avoided, sizeof(avoided));
	vfs_write(file, &fleeing, sizeof(fleeing));
	vfs_write(file, &fled, sizeof(fled));
	monst_base_e::store_user_state(file);
}

void monst_ratoid_e::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &avoid, sizeof(avoid));
	vfs_read(file, &avoided, sizeof(avoided));
	vfs_read(file, &fleeing, sizeof(fleeing));
	vfs_read(file, &fled, sizeof(fled));
	monst_base_e::restore_user_state(file);
}

void monst_ratoid1_e::precache_grenades()
{
	srv_kill(server, spawn_grenade());
}

entity_t *monst_ratoid2_e::spawn_grenade()
{
	if ((rand() & 127) >= 80)
		return srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade");
	return srv_spawn_script(server, "scripts/proj/vgrenade.sc", "hover-grenade");
}

void monst_ratoid2_e::precache_grenades()
{
	srv_kill(server, srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/vgrenade.sc", "hover-grenade"));
}

monst_ratoid3_e::monst_ratoid3_e()
{
	field_ee8 = 0;
}

void monst_ratoid3_e::init()
{
	monst_ratoid_e::init();
	death_glopp_released = false;
}

void monst_ratoid3_e::destroy()
{
	if (field_ee8) {
		srv_kill(server, field_ee8);
		field_ee8 = 0;
	}
	monst_ratoid_e::destroy();
}

void monst_ratoid3_e::c_handler()
{
	monst_ratoid_e::c_handler();
}

static __inline void set_direction(object_e *e, const vec3_t &direction) { cartes_2_ypr(&e->mass.c_rotation, direction); }

void monst_ratoid3_e::release_death_glopp()
{
	if (!death_glopp_released && death_type != 3) {
		vec3_t direction;
		ypr_2_cartes(&direction, mass.c_rotation);
		for (int i = 0; i < 3; i++) {
			if (i == 1)
				direction *= -1.0f;
			else if (i == 2)
				direction.set(0.0f, 1.0f, 0.0f);
			entity_t *spawned = srv_spawn_entity(server, classname_actor_proj_glopp, 0);
			if (spawned && (spawned->type & 2) && (spawned->type_user & 0x400)) {
				actor_proj_glopp_e *glopp = (actor_proj_glopp_e *)spawned;
				glopp->mass.r_position = get_world_pos();
				set_direction(glopp, direction);
				glopp->min_speed = (rand() & 0x80) + 150.0f;
				glopp->max_speed = (rand() & 0x80) + 150.0f;
				glopp->spread = 10.0f;
				glopp->init();
				glopp->damage = damage_ranged;
				glopp->ignore_contact(this, 10.0f, true, false);
			}
		}
		death_glopp_released = true;
	}
}

entity_t *monst_ratoid3_e::spawn_grenade()
{
	int chance = rand();
	if ((chance & 127) >= 100) {
		return srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade");
	} else if ((chance & 127) >= 60) {
		return srv_spawn_script(server, "scripts/proj/vgrenade.sc", "hover-grenade");
	} else {
		return srv_spawn_script(server, "scripts/proj/mgrenade.sc", "homing-grenade");
	}
}

void monst_ratoid3_e::precache_grenades()
{
	srv_kill(server, srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/vgrenade.sc", "hover-grenade"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/mgrenade.sc", "homing-grenade"));
}

void monst_ratoid3_e::gib_body(bool gib)
{
	monst_base_e::gib_body(gib);
	if (flags.gibbed) {
		release_death_glopp();
	}
}

void monst_ratoid3_e::set_alpha(float alpha)
{
	monst_base_e::set_alpha(alpha);
	if (death_type != 10 && model_inst) {
		skmod_set_color(model_inst, skmod_get_part_index(model_inst, "pack"), (((((((int)((alpha * 255.0f)) << 8) | (int)((alpha * 255.0f))) << 8) | (int)((alpha * 255.0f))) << 8) | (int)((alpha * 255.0f))));
	}
}

void monst_ratoid3_e::store_user_state(void *file)
{
	int version = 1;
	vfs_write(file, &version, 4);
	vfs_write(file, &death_glopp_released, 1);
	monst_ratoid_e::store_user_state(file);
}

void monst_ratoid3_e::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &death_glopp_released, 1);
	monst_ratoid_e::restore_user_state(file);
}

monst_ratoidB_e::monst_ratoidB_e()
{
	flags.boss = true;
	flags.dormant = true;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_ratoidB_e::init()
{
	monst_ratoid3_e::init();
}

monst_ratoidB_e::~monst_ratoidB_e()
{
}

void monst_ratoidB_e::destroy()
{
	monst_ratoid3_e::destroy();
}

void monst_ratoidB_e::s_handler()
{
	if (flags.dormant) {
		if (activate.changed && activate.value) {
			net_send_u8(0x83, true);
			next_attack_time = (float)server->loc_time + 3.0f;
		}
	} else {
		monst_base_e::s_handler();
		if (!flags.dormant)
			set_alert_time(20.0f, true);
		if (grenade) {
			flags.idle_pending = false;
			next_attack_time = (float)server->loc_time + 1.0f;
		}
	}
}

void monst_ratoidB_e::c_handler()
{
	monst_base_e::c_handler();
}

void monst_ratoidB_e::update_attack_ai()
{
	float now = server->loc_time;
	if ((anim < 24 || anim > 40) && now > next_attack_time)
		state = 14;
	else
		state = 3;
}

void monst_ratoidB_e::handle_player_behind()
{
	if (anim != 13 && anim != 14 && state != 12 && state != 13) {
		flags.want_turn = true;
	}
}

void monst_ratoidB_e::update_combat_fallback()
{
	if (is_point_in_front(player->mass.r_position))
		update_attack_ai();
	else
		handle_player_behind();
}

entity_t *monst_ratoid1_e::spawn_grenade()
{
	return srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade");
}

entity_t *monst_ratoidB_e::spawn_grenade()
{
	return srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade");
}

bool monst_ratoidB_e::can_turn()
{
	return true;
}
