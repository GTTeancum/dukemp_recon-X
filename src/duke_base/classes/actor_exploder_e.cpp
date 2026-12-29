

// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/actor_exploder_e.h"
#include "game/gen/spawner_entity_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "game/ai_server.h"
#include "game/api.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_explo_e.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

const char **denum_contents(void *data);
static const char *enum_contents_nothing[] = { "Nuke", (const char *)0, 0 };
static const char *enum_contents_ego[] = { "Nuke", (const char *)0, "Small Ego", (const char *)1, "Large Ego", (const char *)2, 0 };
static const char *enum_contents_nuke[] = { "Nuke", (const char *)0, 0 };
static const char *enum_contents_bullet[] = { "Nuke", (const char *)0, "Small Bullet", (const char *)1, "Large Bullet", (const char *)2, "Small Ego", (const char *)3, "Large Ego", (const char *)4, 0 };
static const char *enum_contents_c5[] = { "Nuke", (const char *)0, "Small C5", (const char *)1, "Large C5", (const char *)2, 0 };
static const char *enum_contents_glopp[] = { "Nuke", (const char *)0, "Small Glopp", (const char *)1, "Large Glopp", (const char *)2, 0 };
static const char *enum_scheme_type[] = { "Map Default", (const char *)0, "01:Towering Terror", (const char *)1, "02:Chinatown Chiller", (const char *)2, "03:Metro Madness", (const char *)3, "04:Unholy Underworld", (const char *)4, "05:Fearsome Factory", (const char *)5, "06:Shipping Strain", (const char *)6, "07:Deviant Drilling", (const char *)7, "08:Orbital Oblivion", (const char *)8, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_contents = 0;
static int def_scheme_type = 0;
static bool def_ambient = false;

evalue_def_t actor_exploder_e::evd_contents = { actor_model_e::last_evalue_def(), "contents", 0, &def_contents, ET_DENUM, 0x2, 4, 1, offsetof(actor_exploder_e, contents), -1, offsetof(actor_exploder_e, contents_count), 0, ME_INT, (void *)denum_contents };
evalue_def_t actor_exploder_e::evd_rotation = { &actor_exploder_e::evd_contents, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(actor_exploder_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t actor_exploder_e::evd_scheme_type = { &actor_exploder_e::evd_rotation, "scheme_type", 0, &def_scheme_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(actor_exploder_e, scheme_type), -1, -1, 0, ME_INT, (void *)enum_scheme_type };
evalue_def_t actor_exploder_e::evd_ambient = { &actor_exploder_e::evd_scheme_type, "ambient", 0, &def_ambient, ET_BOOL, 0x0, 1, -1, offsetof(actor_exploder_e, ambient), -1, -1, 0, ME_BOOL, 0 };

actor_exploder_e::actor_exploder_e()
{
	type_user |= 0x4000000;
	contents_count = 0;
	contents = 0;
	scheme_type = def_scheme_type;
	destroyed.assign(PA_output);
	destroyed.set_type(PT_logical);
	regp(&destroyed, "destroyed");
	explosion_sound_kind = 0;
	mass.c_rotation = def_rotation;
	ambient = def_ambient;
	break_sound = 0;
	exploder_def = 0;
	break_sound_path = 0;
	contents_spawner_uid = -1;
	contents_spawner = 0;
	break_health = 15.0f;
	explode.assign(PA_input);
	explode.set_type(PT_logical);
	regp(&explode, "explode");
	s_role = NET_authority;
	c_role = NET_simulated;
}

actor_exploder_e::~actor_exploder_e()
{
}

void actor_exploder_e::init()
{
	track_enabled = false;
	actor_game_fielder_e::init();
	load_exploder_bounds();
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(0x100, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	if (ambient) {
		gravity_disabled = true;
		mass.physics = 0;
	}
}

void actor_exploder_e::post_init()
{
	object_e::post_init();
	tmatcher_t matcher;
	vec3_t up(0.0f, mass.dimensions[1], 0.0f);
	vec3_t down(0.0f, -mass.dimensions[1], 0.0f);
	vec3_t top, bottom;
	top.addm(mass.r_position, up);
	bottom.addm(mass.r_position, down);
	matcher.reset_rules(false);
	matcher.accept_superset(0x100, 0, true);
	matcher.deny_superset(0x100, 0x10000, false);
	matcher.deny_superset(0x100, 0x20000, false);
	matcher.deny_superset(0x100, 0x400, false);
	vec3_t hit;
	if (phys_bound_collide(server, top, bottom, vec3_t(mass.dimensions[0], 0.1f, mass.dimensions[2]), &hit, &matcher, &matcher))
		mass.r_position[1] += hit[1] - bottom[1];
	set_transforms_dirty();
}

void actor_exploder_e::destroy()
{
	actor_game_fielder_e::destroy();
	if (break_sound) {
		if (game_module->get_ai_server(0))
			game_module->get_ai_server(0)->sounds->remove(break_sound_path);
		snd_delete(break_sound);
	}
	break_sound = 0;
	if (contents_spawner)
		contents_spawner->refs--;
	contents_spawner = 0;
}

void actor_exploder_e::init_contents_spawner()
{
	spawn_search("s=%d?u=%d", sid, contents_spawner_uid);
	entity_t *entity = spawn_search_get();
	spawn_search_stop();
	if (!entity || entity->get_classname() != classname_spawner_entity) {
		entity = srv_spawn_entity(server, classname_spawner_entity, 0);
		if (entity) {
			strcpy(entity->name, "exploder");
			((object_e *)entity)->mass.r_position = mass.r_position;
			entity->set_value_size("spawnscript", contents_count);
			for (int i = 0; i < contents_count; i++)
				entity->set_value("spawnscript", i, get_content_script(i));
			char type_name[12];
			sprintf(type_name, "%d", 3);
			entity->set_value("spawn_type", type_name);
			entity->init();
		}
	}
	contents_spawner = (spawner_entity_e *)entity;
	if (entity) {
		contents_spawner_uid = entity->uid;
		entity->refs++;
	}
}

const char **denum_contents(void *data)
{
	actor_exploder_e *object = (actor_exploder_e *)data;
	if (object->contents_family == 0) {
		if (object->container_type == 0)
			return enum_contents_ego;
		if (object->container_type > 0)
			return enum_contents_nuke;
	} else if (object->contents_family == 1) {
		if (object->container_type == 0)
			return enum_contents_bullet;
		if (object->container_type == 1)
			return enum_contents_c5;
		if (object->container_type == 2)
			return enum_contents_glopp;
	}
	return enum_contents_nothing;
}

void actor_exploder_e::load_exploder(const char *type_name, int variant)
{
	def_pool_t *pool = game_module->get_def_pool(DEF_EXPLODERS);
	if (pool) {
		exploder_def = pool->find(type_name, -1);
		if (exploder_def) {
			int part = game_module->parse_map_location(server->name, 0, 0);
			set_model_skin(exploder_def->get_value("model_path", part), exploder_def->get_value("skin_path", variant + part * 10));
			break_sound_path = exploder_def->get_value("break_sound", part);
			break_sound = snd_new(break_sound_path, 0, server);
			debris_type = exploder_def->get_value("debri_type", part);
		}
	}
}

const char *actor_exploder_e::get_content_script(int index)
{
	if (index >= 0 && index <= contents_count - 1) {
		int item = contents[index];
		if (item == 0)
			return "scripts/pwrup/nuke.sc";
		if (contents_family == 0) {
			if (container_type == 0) {
				if (item == 1)
					return "scripts/pwrup/shealth.sc";
				if (item == 2)
					return "scripts/pwrup/lhealth.sc";
			}
		} else if (contents_family == 1) {
			if (container_type == 0) {
				if (item == 1)
					return "scripts/pwrup/sbullet.sc";
				if (item == 2)
					return "scripts/pwrup/lbullet.sc";
				if (item == 3)
					return "scripts/pwrup/shealth.sc";
				if (item == 4)
					return "scripts/pwrup/lhealth.sc";
			} else if (container_type == 1) {
				if (item == 1)
					return "scripts/pwrup/sc5.sc";
				if (item == 2)
					return "scripts/pwrup/lc5.sc";
			} else if (container_type == 2) {
				if (item == 1)
					return "scripts/pwrup/sglopp.sc";
				if (item == 2)
					return "scripts/pwrup/lglopp.sc";
			}
		}
	}
	return 0;
}

void actor_exploder_e::take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (mass.physics && (server->flags & 8)) {
		break_health -= damage;
		if (break_health <= 0.0f) {
			mass.physics = 0;
			unsigned char message = 1;
			net_send(&message, sizeof(message), true);
		}
	}
}

void actor_exploder_e::break_open()
{
	mass.physics = 0;
	if (contents_spawner) {
		contents_spawner->spawn_from_scripts();
	}
}

void actor_exploder_e::handle_net_message(unsigned char message)
{
	switch (message) {
	case 1:
		break_open();
		return;
	default:
		return;
	}
}

void actor_exploder_e::c_handler()
{
	if (!ambient) {
		actor_game_fielder_e::c_handler();
		if (break_sound && !snd_playing(break_sound)) {
			if (game_module->get_ai_server(0))
				game_module->get_ai_server(0)->sounds->remove(break_sound_path);
		}
		if (!contents_spawner)
			init_contents_spawner();
		if (explode.changed) {
			explode.reset();
			take_damage(0, break_health + 100.0f, vec3_t(0.0f, 0.0f, 0.0f), 0, 0);
		}
	}
}

void actor_exploder_e::play_break_effects(int how)
{
	draw_enabled = false;
	mass.physics = 0;
	if (break_sound && game_module->get_ai_server(0) && game_module->get_ai_server(0)->sounds->expired(break_sound_path, (float)server->loc_time)) {
		snd_play(break_sound);
		game_module->get_ai_server(0)->sounds->add(break_sound_path, (float)server->loc_time);
	}
	actor_debris_e *debris = (actor_debris_e *)game_module->spawn_unsaved_entity(server, classname_actor_debris, 0);
	if (debris && !strcmp("actor_debris", debris->get_classname())) {
		debris->set_debris_type(debris_type.get_text());
		debris->set_debris_value("force_multiplier", how + 2.0f);
		debris->set_debris_value("amount_min", 8.0f);
		debris->set_debris_value("amount_max", 12.0f);
		debris->set_debris_value("scale_min", 1.0f);
		debris->set_debris_value("scale_max", 2.0f);
		debris->set_debris_value("flare_deg", 360.0f);
		debris->mass.r_position = get_world_pos();
		debris->init();
	}
	if (how > -1 && container_type != 0) {
		if (container_type == 1) {
			if (how == 0) {
				actor_explo_e *explo = (actor_explo_e *)game_module->spawn_unsaved_entity(server, classname_actor_explo, 0);
				if (explo) {
					explo->set_value("explosion_type", "1");
					explo->set_value("damage_amount", "40");
					explo->set_explosion_kind(explosion_sound_kind);
					explo->init();
					explo->mass.r_position = mass.r_position;
				}
			} else if (how == 1) {
				actor_explo_e *explo = (actor_explo_e *)game_module->spawn_unsaved_entity(server, classname_actor_explo, 0);
				if (explo) {
					explo->set_value("explosion_type", "2");
					explo->set_value("damage_amount", "60");
					explo->set_explosion_kind(explosion_sound_kind);
					explo->init();
					explo->mass.r_position = mass.r_position;
				}
			}
		} else if (container_type == 2) {
			actor_explo_e *explo = (actor_explo_e *)game_module->spawn_unsaved_entity(server, classname_actor_explo, 0);
			if (explo) {
				explo->set_value("explosion_type", "0");
				explo->set_explosion_kind(explosion_sound_kind);
				explo->init();
				explo->mass.r_position = mass.r_position;
				explo->puddle.used = true;
				explo->puddle.size = mass.dimensions;
			}
		} else if (container_type == 3) {
			actor_explo_e *explo = (actor_explo_e *)game_module->spawn_unsaved_entity(server, classname_actor_explo, 0);
			if (explo) {
				explo->set_value("explosion_type", "1");
				explo->set_value("damage_amount", "40");
				explo->set_explosion_kind(explosion_sound_kind);
				explo->init();
				explo->mass.r_position = mass.r_position;
			}
		}
	}
	destroyed.send(sid, uid, 1);
}

void actor_exploder_e::load_exploder_bounds()
{
	if (game_module->get_def_pool(DEF_EXPLODERS)) {
		def_obj_t *def = game_module->get_def_pool(DEF_EXPLODERS)->find(get_default_name(), -1);
		if (def)
			set_dimensions(def->get_point("dimensions", -1));
	}
}

const char *actor_exploder_e::get_damage_effect_script(float *)
{
	return "scripts/particles/damage_metal.sc";
}

void actor_exploder_e::store_user_state(void *file)
{
	int version = 1;
	actor_game_fielder_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &contents_spawner_uid, 4);
	vfs_write(file, &break_health, 4);
}

void actor_exploder_e::restore_user_state(void *file)
{
	actor_game_fielder_e::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &contents_spawner_uid, 4);
	vfs_read(file, &break_health, 4);
}

evalue_def_t *actor_exploder_e::get_evalue_root()
{
	return &evd_ambient;
}

