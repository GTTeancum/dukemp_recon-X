// Names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/loop_forever.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/actor_camera_e.h"
#include "game/gen/actor_forcefield_e.h"
#include "game/gen/actor_gibs_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/actor_weap_pbomb_e.h"
#include "game/gen/actor_weap_x3000_e.h"
#include "game/gen/actor_jetpack_e.h"
#include "game/gen/actor_proj_pbomb_e.h"
#include "game/gen/area_teleport_e.h"
#include "game/gen/area_switch_e.h"
#include "game/gen/game_track_auto_e.h"
#include "game/gen/arrow_e.h"
#include "game/gen/monkey_bar_e.h"
#include "game/game_material.h"
#include "game/gen/flashlight_e.h"
#include "game/gen/map_settings_e.h"
#include "game/gen/game_track_base_e.h"
#include "game/gen/mover_adv_e.h"
#include "game/gen/player_start_e.h"
#include "game/gen/monst_base_e.h"
#include "game/gen/ui_text_e.h"
#include "game/ai_server.h"
#include "game/monst_types.h"
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/game_module_t.h"
#include "game/game_process.h"
#include "game/game_state.h"
#include "p3/if_material.h"
#include "game/give_types.h"

const char *classname_actor_player = "actor_player";


// Shaders of the body: plain, berserk, shielded, both.
static const char *player_skins[] = {
	"models/e01/player/duke.shd", "models/e01/player/duke_beserk_fx.shd", "models/e01/player/duke_shielded.shd", "models/e01/player/duke_shielded_beserk_fx.shd"
};

// Console variables that tune the player; value is the last one read.
struct player_cvar_t {
	cvar_t *cvar;
	float value;
	const char *name;
};
static player_cvar_t player_cvars[] = {
	{ 0, -1.0f, "g_p_speed" },
	{ 0, -1.0f, "g_p_jump" },
	{ 0, -1.0f, "g_p_boost" },
	{ 0, -1.0f, "g_p_boost_up" },
	{ 0, -1.0f, "g_p_boost_down" },
	{ 0, -1.0f, "g_p_boost_sweet" },
	{ 0, -1.0f, "g_p_stair" },
	{ 0, -1.0f, "g_p_grab" },
	{ 0, -1.0f, "g_p_aa" },
	{ 0, -1.0f, "g_p_da" },
	{ 0, -1.0f, "g_p_ag" },
	{ 0, -1.0f, "g_p_dg" },
	{ 0, -1.0f, "g_p_fall" },
	{ 0, -1.0f, "g_p_hang1" },
	{ 0, -1.0f, "g_p_hang2" },
	{ 0, -1.0f, "g_p_jet_i" },
	{ 0, -1.0f, "g_p_jet_v" },
	{ 0, -1.0f, "g_p_jet_h" },
	{ 0, -1.0f, "g_p_jet_max" },
	{ 0, -1.0f, "g_p_cam_vtol" },
	{ 0, -1.0f, "g_p_cam_htol" },
	{ 0, -1.0f, "g_p_god" },
	{ 0, -1.0f, "g_p_hover" },
	{ 0, -1.0f, "g_rpg" },
	{ 0, -1.0f, "g_fps" },
	{ 0, -1.0f, "g_zoom_type" },
	{ 0, -1.0f, "g_autoswitch" },
};

// Sounds of the player: directory and files of every event.
static const char *player_sounds[16][12] = {
	{ "sounds/e01/player", "vs_jump1.ogg", "vs_jump2.ogg", "vs_jump3.ogg", "vs_jump4.ogg", "vs_jump5.ogg", 0 },
	{ "sounds/e01/player", "vs_jumpd1.ogg", "vs_jumpd2.ogg", "vs_jumpd3.ogg", "vs_jumpd4.ogg", "vs_jumpd5.ogg", 0 },
	{ "sounds/e01/player", "vs_hardland.ogg", 0 },
	{ "sounds/e01/player", "vs_pain1.ogg", "vs_pain2.ogg", "vs_pain3.ogg", "vs_pain4.ogg", "vs_pain5.ogg", 0 },
	{ "sounds/e01/player", "vs_pain_burn1.ogg", "vs_pain_burn2.ogg", 0 },
	{ "sounds/e01/player", "vs_death1.ogg", "vs_death2.ogg", "vs_death3.ogg", 0 },
	{ "sounds/e01/player", "vs_death_fall1.ogg", "vs_death_fall2.ogg", "vs_death_fall3.ogg", 0 },
	{ "sounds/e01/player", "vs_death_gib1.ogg", "vs_death_gib2.ogg", "vs_death_gib3.ogg", 0 },
	{ "sounds/e01/player", "vs_death_drown1.ogg", "vs_death_drown2.ogg", "vs_death_drown3.ogg", 0 },
	{ "sounds/e01/player", "vs_pullup1.ogg", "vs_pullup2.ogg", "vs_pullup3.ogg", "vs_pullup4.ogg", "vs_pullup5.ogg", 0 },
	{ "sounds/e01/player", "vs_kick1.ogg", "vs_kick2.ogg", "vs_kick3.ogg", 0 },
	{ "sounds/e01/voice", "du_whew1.ogg", "du_whew2.ogg", 0 },
	{ "sounds/e01/player", "w_grab.ogg", 0 },
	{ "sounds/e01/player", "w_monkey_grab.ogg", 0 },
	{ "sounds/e01/weap", "kick.ogg", 0 },
	{ "sounds/e01/other", "bodyfall.ogg", 0 },
};

// Names of the animation states, of the additional ones and of the pain states in the .def files.
static const char *player_state_names[] = {
	"PS_none", "PS_idle", "PS_step", "PS_running", "PS_crouching", "PS_jump_leap", "PS_jump_float", "PS_jump_fall", "PS_jump_double",
	"PS_climb_idle", "PS_climb_up", "PS_climb_down", "PS_monkey_idle", "PS_monkey_move", "PS_monkey_crouching", "PS_hang_idle",
	"PS_hang_climb", "PS_jetpack_idle", "PS_teleport", "PS_kick_slide", "PS_death1", "PS_death2", "PS_death_pit", 0
};
static const char *player_additive_names[] = {
	"PAS_none", "PAS_idle", "PAS_look_up", "PAS_kick", "PAS_kick_jump", "PAS_kick_crush", "PAS_button_left", "PAS_button_right",
	"PAS_button_lvr_left", "PAS_button_lvr_right", "PAS_stumble", "PAS_gator_beat", "PAS_idle_alt1", "PAS_idle_alt2", "PAS_idle_alt3",
	"PAS_pushed", "PAS_pushed_air", "PAS_address_left", "PAS_address_right"
};
static const char *player_pain_names[] = {
	"PPS_none", "PPS_default"
};

// Animations of the player from scripts/player.def. Class and object names ours.
class player_anim_set_t : public anim_set_t {	// size 0x20, vtable 0x136560
public:
	virtual int find_id(const char *name)
	{
		int i = 0;
		while (i < 23) {
			if (stricmp(name, player_state_names[i++]) == 0)
				return i - 1;
		}
		return -1;
	}
};
class player_additive_set_t : public anim_set_t {	// size 0x20, vtable 0x13656c
public:
	virtual int find_id(const char *name)
	{
		int i = 0;
		while (i < 19) {
			if (stricmp(name, player_additive_names[i++]) == 0)
				return i - 1;
		}
		return -1;
	}
};
class player_pain_set_t : public anim_set_t {	// size 0x20, vtable 0x136578
public:
	virtual int find_id(const char *name)
	{
		int i = 0;
		while (i < 2) {
			if (stricmp(name, player_pain_names[i++]) == 0)
				return i - 1;
		}
		return -1;
	}
};
// Named like the blocks of player.def; these names give the order 0x181ea8, 0x181ee8, 0x181ec8 of the original (STRONG).
static player_anim_set_t player_anims;
static player_additive_set_t player_anims_add;
static player_pain_set_t player_anims_pain;

static const float fade_time = 0.2f;	// seconds that the picture takes to fade in and out
static const float push_force = 15.0f;
static const float decay_time = 0.75f;	// seconds for one point of the health above the maximum
static const float camera_near = 5.0f;	// distances of the camera for the duration of its movement
static const float camera_far = 100.0f;

// States in which 0x7f030 says no.
static int calm_states[] = { 0, 1, 2, 4, 13, 16, 17, -1 };

actor_player_e::actor_player_e()
{
	held_weapon = 0;
	pending_weapon = 0;
	edge_constraint = 0;
	mass.walkable_epsi = 0.7f;
	type_user |= 0x100;
	live_stats = &game_module->state->stats;
	live_stats->refresh_hud = true;
	memset(states, 0, sizeof(states));
	states[0] = new player_state_0_t;
	states[1] = new player_state_1_t;
	states[2] = new player_state_2_t;
	states[3] = new player_state_3_t;
	states[4] = new player_state_4_t;
	states[5] = new player_state_5_t;
	states[6] = new player_state_6_t;
	states[7] = new player_state_7_t;
	states[8] = new player_state_8_t;
	states[9] = new player_state_9_t;
	states[10] = new player_state_10_t;
	states[11] = new player_state_11_t;
	states[12] = new player_state_12_t;
	states[13] = new player_state_13_t;
	states[14] = new player_state_14_t;
	states[15] = new player_state_15_t;
	states[16] = new player_state_16_t;
	states[17] = new player_state_17_t;
	state_id = 0;
	set_state(3);
	wanted_main_anim_state = 0;
	main_anim_state = 0;
	old_main_anim_state = 0;
	wanted_additive_state = 0;
	additive_state = 0;
	old_additive_state = 0;
	wanted_pain_state = 0;
	pain_state = 0;
	old_pain_state = 0;
	restart_anims = false;
	skip_anim_blend = false;
	wait_for_action_release = false;
	unlimited_ammo = false;
	input_bits = 0;
	old_input_bits = 0;
	memset(event_sound_channels, 0, sizeof(event_sound_channels));
	pain_weight = 0.0f;
	jump_start_time = 0.0f;
	boost_block_time = 0.0f;
	last_land_time = 0.0f;
	footstep_clock = 0.0f;
	steady_move_time = 0.0f;
	step_start_time = 0.0f;
	camera_tolerance_time = 0.0f;
	field_e30 = false;
	respawn_countdown = 0.0f;
	restart_requested = false;
	last_edge_hang_time = 0.0f;
	body_skin_index = 0;
	push_anim_request = 0;
	push_end_time = 0.0f;
	touched_movers = new vptrlist_t;
	touched_movers->init_mm(16, &game_module->mm);
	hint_arrows = new vptrlist_t;
	hint_arrows->init_mm(4, &game_module->mm);
	damage_effects = new vptrlist_t;
	damage_effects->init_mm(4, &game_module->mm);
	seen_monsters = new vptrlist_t;
	seen_monsters->init_mm(16, &game_module->mm);
	memset(additive_anims, 0, sizeof(additive_anims));
	memset(fading_additive_anims, 0, sizeof(fading_additive_anims));
	memset(main_anims, 0, sizeof(main_anims));
	memset(main_anim_tags, 0, sizeof(main_anim_tags));
	memset(fading_anims, 0, sizeof(fading_anims));
	memset(transition_anims, 0, sizeof(transition_anims));
	memset(transition_anim_tags, 0, sizeof(transition_anim_tags));
	memset(pain_anims, 0, sizeof(pain_anims));
	anim_fade_start = 0.0f;
	additive_fade_start = 0.0f;
	main_anim_priority = 0.0f;
	played_bodyfall = false;
	use_requested = false;
	mass.stair_height = -1;
	use_target = 0;
	teleporter = 0;
	edge_object = 0;
	porkchopper = 0;
	flashlight = 0;
	jetpack_actor = 0;
	field_c04 = 0;
	right_finger_bone = 0;
	memset(kick_hits, 0, sizeof(kick_hits));
	spine_pose = 0;
	spine_pose_anim = 0;
	spine_bend = 0.0f;
	level_anim_weight = 1.0f;
	uphill_anim_weight = 0.0f;
	downhill_anim_weight = 0.0f;
	ground_pitch = 0.0f;
	camera_input_history = new input_history_t;
	if (camera_input_history)
		camera_input_history->reset_history(false, true);
	extra_rotation.set(0.0f, 0.0f, 0.0f);
	set_transforms_dirty();
	shadow_width = 1.0f;
	popup_height_offset = 0.0f;
	push_velocity.set(0.0f, 0.0f, 0.0f);
	clear_movement(true);
	in_funk_area = false;
	zoom_active = false;
	spawn_fade_done = false;
	if (game_module->state->respawn_state < 0) {
		field_ecc = 4;
		game_module->state->respawn_state = 0;
	} else
		field_ecc = -1;
	weapon_change_sound = 0;
	berserk_sound = 0;
	voice_sound = 0;
	voice_countdown = 0.0f;
	voice_is_path = false;
	force_pending_voice = false;
	field_ec0 = false;
	auto_weapon_index = -1;
	auto_switch_countdown = 0.0f;
	field_e31 = false;
	have_pre_draw = true;
	memset(pickup_sounds, 0, sizeof(pickup_sounds));
	s_role = (ent_role_t)3;
	c_role = (ent_role_t)2;
}

actor_player_e::~actor_player_e()
{
	delete camera_input_history;
	for (int i = 0; i < 18; i++)
		delete states[i];
	touched_movers->remove_all();
	while (hint_arrows->get_first()) {
		mem_sys_free(vptrlist_t::get_ptr(hint_arrows->get_first()));
		hint_arrows->remove_pos(hint_arrows->get_first());
	}
	delete touched_movers;
	delete hint_arrows;
	seen_monsters->remove_all();
	delete seen_monsters;
}

void actor_player_e::init()
{
	entity_t *start = 0;
	vec3_t position = mass.r_position;
	vec3_t rotation = mass.c_rotation;
	int tries = 0;
	int i;
	init_collision_rules();
	load_player_dimensions();
	clear_movement(true);
	schedule_ai_request(get_time() + 0.25, 6);
	while (!start && tries < 2) {
		game_state_t *state;
		if (tries == 0 && (state = game_module->state, !strcmp(server->name, state->checkpoint_map)))
			spawn_search("s=%d?t=%d?n=%s", sid, 1, state->checkpoint_name);
		else
			spawn_search("s=%d?t=%d?Y=%d", sid, 0x200000, 2);
		start = spawn_search_get();
		if (start) {
			if (start->type & 0x200400)
				((player_start_e *)start)->utilized.send(sid, start->uid, 1);
			position = ((player_start_e *)start)->mass.r_position;
			rotation = ((player_start_e *)start)->mass.c_rotation;
		}
		spawn_search_stop();
		tries++;
	}
	if (!game_module->game->paused) {
		mass.r_position = position;
		mass.c_rotation = rotation;
	}
	set_transforms_dirty();
	actor_game_fielder_e::init();
	if (game_module->state->checkpoint_track != -1) {
		spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 0x20, 1, game_module->state->checkpoint_track);
		game_track_base_e *track = (game_track_base_e *)spawn_search_get();
		if (track && track != current_track) {
			current_track = track;
			track_step = track_segment = -3;
		}
		spawn_search_stop();
	}
	set_checkpoint(server->name, start ? start->name : "");
	right_finger_bone = skmod_get_bone_index(model_inst, "Bip01 R Finger0");
	camera_input_history->reset_history(false, true);
	update_camera_input();
	for (entity_base_t *child = child_list; child; child = child->next_in_context) {
		if ((child->type & 0x40) && !stricmp(child->name, "flashlight"))
			flashlight = (entity_t *)child;
	}
	precache_gibs_and_sounds();
	for (i = 0; i < 4; i++)
		pickup_sounds[1][i] = snd_new("sounds/e01/powerups/pu_health.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		pickup_sounds[2][i] = snd_new("sounds/e01/powerups/pu_ammo.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		pickup_sounds[3][i] = snd_new("sounds/e01/powerups/pu_weapon.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		pickup_sounds[4][i] = snd_new("sounds/e01/powerups/pu_berserk.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		pickup_sounds[7][i] = snd_new("sounds/e01/powerups/pu_key.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		pickup_sounds[6][i] = snd_new("sounds/e01/powerups/pu_nuke.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		pickup_sounds[8][i] = snd_new("sounds/e01/powerups/pu_shieldbelt.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		pickup_sounds[9][i] = snd_new("sounds/e01/powerups/pu_jetpack.ogg", 0, (entity_proc_t *)-1);
	for (i = 0; i < 4; i++)
		pickup_sounds[10][i] = snd_new("sounds/e01/powerups/power_up.ogg", 0, (entity_proc_t *)-1);
	player_anims.add_ref();
	player_anims.load("scripts/player.def", "player_anims", 23);
	player_anims_add.add_ref();
	player_anims_add.load("scripts/player.def", "player_anims_add", 19);
	player_anims_pain.add_ref();
	player_anims_pain.load("scripts/player.def", "player_anims_pain", 2);
	weapon_change_sound = snd_new("sounds/e01/player/change_weap.ogg", 0, (entity_proc_t *)-1);
	berserk_sound = snd_new("sounds/e01/other/double_damage.ogg", 4, server);
	jetpack_actor = (actor_jetpack_e *)game_module->spawn_unsaved_entity(server, classname_actor_jetpack, "player_jetpack");
	if (jetpack_actor) {
		possess(jetpack_actor);
		jetpack_actor->init();
	}
	turn_off_flashlight();
	request_weapon(live_stats->weapon);
	finish_weapon_change();
	wanted_main_anim_state = 1;
	update_animations();
	set_state(3);
	clear_expired_messages();
	base_camera_scale = 1.0f;
	int count = model_inst ? skmod_get_part_count(model_inst) : 0;
	for (i = 0; i < count; i++) {
		if (!stricmp(skmod_get_part_name(model_inst, i), "hide"))
			skmod_set_part_visible(model_inst, i, false);
	}
}

void actor_player_e::destroy()
{
	int i, j;
	for (i = 0; model_inst && i < 12; i++) {
		if (additive_anims[i])
			skmod_remove_anim(model_inst, additive_anims[i]);
		if (fading_additive_anims[i])
			skmod_remove_anim(model_inst, fading_additive_anims[i]);
		if (main_anims[i])
			skmod_remove_anim(model_inst, main_anims[i]);
		if (fading_anims[i])
			skmod_remove_anim(model_inst, fading_anims[i]);
		if (transition_anims[i])
			skmod_remove_anim(model_inst, transition_anims[i]);
		if (pain_anims[i])
			skmod_remove_anim(model_inst, pain_anims[i]);
	}
	for (i = 0; i < 32; i++) {
		for (j = 0; j < 4; j++) {
			if (pickup_sounds[i][j])
				snd_delete(pickup_sounds[i][j]);
		}
	}
	if (spine_pose_anim)
		skmod_rmv_pose_animation(model_inst, spine_pose_anim);
	if (spine_pose)
		skmod_close_pose(spine_pose);
	spine_pose = 0;
	spine_pose_anim = 0;
	if (jetpack_actor)
		jetpack_actor->detach();
	for (i = 0; i < 2; i++) {
		if (event_sound_channels[i])
			snd_delete(event_sound_channels[i]);
		event_sound_channels[i] = 0;
	}
	if (weapon_change_sound)
		snd_delete(weapon_change_sound);
	weapon_change_sound = 0;
	if (berserk_sound)
		snd_delete(berserk_sound);
	berserk_sound = 0;
	if (voice_sound)
		snd_delete(voice_sound);
	voice_sound = 0;
	set_edge_constraint(0);
	while (hint_arrows->get_first()) {
		hint_arrow_t *hint = (hint_arrow_t *)hint_arrows->get_first()->ptr;
		if (hint->arrow) {
			hint->arrow->refs--;
			srv_kill(hint->arrow->server, hint->arrow);
		}
		delete hint;
		hint_arrows->remove_first();
	}
	while (damage_effects && damage_effects->get_first()) {
		delete (damage_effect_t *)damage_effects->get_first()->ptr;
		damage_effects->remove_pos(damage_effects->get_first());
	}
	delete damage_effects;
	damage_effects = 0;
	actor_game_fielder_e::destroy();
	player_anims.release();
	player_anims_add.release();
	player_anims_pain.release();
}

void actor_player_e::init_collision_rules()
{
	tmatcher_t *coll = &mass.coll_matcher;
	coll->reset_rules(true);
	tmatcher_t *stop = &mass.stop_matcher;
	stop->reset_rules(true);
	coll->deny_ptr(this);
	stop->deny_ptr(this);
	coll->deny_superset(2, 0x2000, false);
	coll->deny_superset(2, 0x200000, false);
	coll->deny_superset(2, 0x80, false);
	coll->deny_superset(0x100, 0x10000, false);
	stop->deny_superset(2, 0x1000, false);
	stop->deny_superset(2, 0x20000, false);
	stop->deny_superset(2, 0x40, false);
	stop->deny_superset(2, 0x400, false);
	stop->deny_superset(2, 0x2000, false);
	stop->deny_superset(2, 0x200000, false);
	stop->deny_superset(2, 0x8000, false);
	stop->deny_superset(2, 0x1000000, false);
	stop->deny_superset(2, 0x80, false);
	stop->deny_superset(0x200000, 0x40, false);
	stop->deny_superset(0x200000, 0x400, false);
	stop->deny_superset(0x100, 0x4000, false);
	stop->deny_superset(0x100, 0x10000, false);
}

void actor_player_e::clear_expired_messages()
{
	game_module->clear_hud_messages(true);
}

void actor_player_e::load_player_dimensions()
{
	def_pool_t *pool = game_module->get_def_pool(DEF_PLAYER);
	if (pool) {
		def_obj_t *def = pool->find("player_info", -1);
		if (def)
			set_dimensions(def->get_point("dimensions", -1));
	}
}

float actor_player_e::get_player_cvar(int index)
{
	return player_cvars[index].value;
}

void actor_player_e::set_state(int new_state)
{
	int previous = state_id;
	states[previous]->leave(this, new_state);
	state_id = new_state;
	states[new_state]->enter(this, previous);
}

void actor_player_e::request_main_anim(int value)
{
	wanted_main_anim_state = value;
}

void actor_player_e::request_additive_anim(int state)
{
	if (state == 3) {
		if (additive_state != state)
			field_e30 = false;
	} else if (state == 10 && additive_state != state) {
		play_event_sound(2, 0);
		add_forcefield_hit(vec3_t(-90.0f, 0.0f, 0.0f));
	}
	wanted_additive_state = state;
}

void actor_player_e::request_pain_anim(int value)
{
	if (value && state_id == 10)
		return;
	wanted_pain_state = value;
}

void actor_player_e::set_edge_constraint(entity_t *entity)
{
	if (edge_constraint)
		phys_constraint_delete(server, edge_constraint);
	edge_constraint = 0;
	if (entity)
		edge_constraint = phys_constraint_create(server, 1, entity, this);
}

void actor_player_e::suspend_gameplay()
{
	actor_game_fielder_e::suspend_gameplay();
	gravity_disabled = false;
	clear_movement(true);
	set_state(0);
	set_anim_visibility(false);
	mass.bsphere.radius = 5000.0f;
	if (held_weapon)
		held_weapon->mass.bsphere.radius = 5000.0f;
}

void actor_player_e::resume_gameplay()
{
	actor_game_fielder_e::resume_gameplay();
	if (state_id == 13) {
		track_enabled = false;
	} else if (wm_get_object(0) && wm_get_object(0)->server == server) {
		if (state_id == 0)
			set_state(3);
		update_track();
	}
	set_anim_visibility(true);
	load_player_dimensions();
	if (held_weapon)
		held_weapon->set_dimensions(held_weapon->mass.dimensions);
}

void actor_player_e::clear_movement(bool stop_push)
{
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	move_velocity.set(0.0f, 0.0f, 0.0f);
	wanted_move_velocity.set(0.0f, 0.0f, 0.0f);
	old_physics_velocity.set(0.0f, 0.0f, 0.0f);
	if (stop_push) {
		if (push_velocity.length_squared() > 0.001f)
			push_end_time = server ? (float)server->loc_time : 0.0f;
		push_velocity.set(0.0f, 0.0f, 0.0f);
	}
	force_clear();
}

void actor_player_e::set_anim_visibility(bool on)
{
	int i;
	if (!on) {
		i = 0;
		while (i < 12 && fading_anims[i])
			skmod_remove_anim(model_inst, fading_anims[i++]);
		memset(fading_anims, 0, sizeof(fading_anims));
		i = 0;
		while (i < 12 && transition_anims[i])
			skmod_remove_anim(model_inst, transition_anims[i++]);
		memset(transition_anims, 0, sizeof(transition_anims));
		i = 0;
		while (i < 12 && main_anims[i])
			skmod_set_anim_parm(model_inst, main_anims[i++], 4, 0.0f);
		i = 0;
		while (additive_anims[i] && i < 12)
			skmod_set_anim_parm(model_inst, additive_anims[i++], 4, 0.0f);
		i = 0;
		while (i < 12 && pain_anims[i])
			skmod_set_anim_parm(model_inst, pain_anims[i++], 4, 0.0f);
	} else {
		i = 0;
		while (i < 12 && main_anims[i])
			skmod_set_anim_parm(model_inst, main_anims[i++], 4, 1.0f);
		i = 0;
		while (additive_anims[i] && i < 12)
			skmod_set_anim_parm(model_inst, additive_anims[i++], 4, 1.0f);
	}
}

void actor_player_e::precache_gibs_and_sounds()
{
	char name[256];
	actor_gibs_e *gibs = (actor_gibs_e *)game_module->spawn_unsaved_entity(server, classname_actor_gibs, 0);
	gibs->set_gib_type("duke");
	gibs->init();
	srv_kill(server, gibs);
	for (int i = 0; i < 16; i++) {
		const char **file = player_sounds[i];
		const char *dir = *file++;
		while (*file) {
			sprintf(name, "%s/%s", dir, *file++);
			snd_delete(snd_new(name, 0, (entity_proc_t *)-1));
		}
	}
}

void actor_player_e::build_camera_matrices(matrix_t *matrix, matrix_t *inverse)
{
	axial_t axial;
	float near_clip, far_clip, fov;
	map_settings_e *settings = game_module->get_map_settings(server);
	update_transforms();
	rend_projection_get(&near_clip, &far_clip, &fov);
	if (atof(cvar_get("g_cam_near")->value) != near_clip || atof(cvar_get("g_cam_far")->value) != far_clip || atof(cvar_get("g_cam_fov")->value) != fov)
		rend_projection_change(atof(cvar_get("g_cam_near")->value), atof(cvar_get("g_cam_far")->value), atof(cvar_get("g_cam_fov")->value));
	if (settings && settings->far_clip != -1) {
		rend_projection_get(&near_clip, &far_clip, &fov);
		rend_projection_change(near_clip, settings->far_clip, fov);
	}
	if (state_id == 16) {
		axial.unify();
		float height = atof(cvar_get("g_rpg")->value);
		axial.translate(get_world_pos() + vec3_t(0.0f, height, 0.0f));
		axial.rotate(vec3_t(-90.0f, 0.0f, 0.0f));
	} else {
		axial.unify();
		axial.translate(get_world_pos() + vec3_t(0.0f, 40.0f, 0.0f));
		axial.rotate(mass.c_rotation);
	}
	*matrix = axial.matrix;
	*inverse = axial.inverse;
}

void actor_player_e::move_to_server(entity_proc_t *new_server)
{
	actor_game_fielder_e::move_to_server(new_server);
	current_track = 0;
	jump_start_time = 0.0f;
	boost_block_time = 0.0f;
	last_land_time = 0.0f;
	last_dust_check_time = 0.0f;
	additive_fade_start = 0.0f;
	anim_fade_start = 0.0f;
	footstep_clock = 0.0f;
	steady_move_time = 0.0f;
	camera_tolerance_time = 0.0f;
	set_state(3);
	request_main_anim(1);
	update_animations();
	precache_gibs_and_sounds();
	update_track();
}

bool actor_player_e::is_event_sound_playing(int index)
{
	if (index < 0 || index > 1 || !event_sound_channels[index])
		return false;
	return snd_playing(event_sound_channels[index]) ? true : false;
}

void actor_player_e::play_event_sound(int event, int channel)
{
	char name[256];
	int count = 1;
	const char *file = 0;
	if (channel < 0 || channel > 1)
		return;
	if (channel == 0 && voice_sound && snd_playing(voice_sound))
		return;
	if (event_sound_channels[channel])
		snd_delete(event_sound_channels[channel]);
	event_sound_channels[channel] = 0;
	const char **list = player_sounds[event];
	const char *dir = *list;
	for (list++; *list; list++) {
		if (rand() % 100 <= 100 / count++)
			file = *list;
	}
	if (file) {
		int flags;
		if (channel == 0)
			flags = 0;
		else
			flags = 1;
		sprintf(name, "%s/%s", dir, file);
		event_sound_channels[channel] = snd_new(name, flags, server);
		if (event_sound_channels[channel]) {
			if (channel)
				snd_position(event_sound_channels[channel], get_world_pos());
			snd_play(event_sound_channels[channel]);
		}
	}
}

void actor_player_e::play_voice(const char *path, float delay, bool a3, bool a4)
{
	def_pool_t *pool = game_module->get_def_pool(DEF_PLAYER);
	const char *file = 0;
	if (delay > 0.0f && !force_pending_voice) {
		pending_voice = path;
		voice_countdown = delay;
		voice_is_path = a3;
		force_pending_voice = a4;
		return;
	}
	if (!a4 && voice_sound && snd_playing(voice_sound))
		return;
	if (live_stats->health <= 0)
		return;
	if (!a4 && force_pending_voice)
		return;
	if (event_sound_channels[0])
		snd_delete(event_sound_channels[0]);
	event_sound_channels[0] = 0;
	if (a3) {
		file = path;
	} else {
		if (!pool)
			return;
		def_obj_t *def = pool->find("player_voices", -1);
		if (!def)
			return;
		int count = 1;
		const char *value = def->get_value(path, 0);
		if (!value)
			return;
		while (value && *value) {
			if (rand() % 100 < 100 / count)
				file = value;
			value = def->get_value(path, count++);
		}
	}
	if (!file)
		return;
	if (voice_sound)
		snd_delete(voice_sound);
	voice_sound = snd_new(file, 8, (entity_proc_t *)-1);
	if (voice_sound)
		snd_play(voice_sound);
	force_pending_voice = false;
}

void actor_player_e::show_hint_arrow(entity_t *target)
{
	hint_arrow_t *hint = 0;
	float yaw = 0.0f;
	bool on_ground = false;
	int end = 0;
	bool show = true;
	if (target && atoi(cvar_get("g_hint_arrows")->get_value())) {
		game_track_auto_e *track = (game_track_auto_e *)target;
		vec3_t pos;
		vec3_t ground;
		float to_start, to_end;
		if ((target->type & 0x20) && (target->type_user & 1) && track->get_track_type() == 2) {
			show = track->hint_arrow;
			track->can_enter_track(this, &to_start, &to_end, 0);
			if (to_start < to_end) {
				end = 1;
				pos = track->route_point[0];
			} else {
				end = 2;
				pos = track->route_point[track->route_point_count - 1];
			}
			pos[1] = mass.r_position[1];
		} else {
			if ((target->type & 0x20) && (target->type_user & 0x20))
				show = ((area_switch_e *)target)->hint_arrow;
			pos = ((object_e *)target)->get_world_pos();
		}
		if (show) {
			vptrlist_t::node_t *n = hint_arrows->get_first();
			while (n && !hint) {
				hint_arrow_t *h = (hint_arrow_t *)n->ptr;
				if (h->target == target && h->track_end == end)
					hint = h;
				n = n->next;
			}
			if (!hint) {
				if (current_track)
					current_track->project_point_to_track(&pos);
				colldesc_t *desc = phys_ray_test(server, pos, pos - vec3_t(0.0f, 3000.0f, 0.0f), &mass.stop_matcher, &mass.stop_matcher);
				if (desc)
					pos = desc->local_pos + vec3_t(0.0f, mass.dimensions[1], 0.0f);
				if (end == 1 || end == 2) {
					actor_game_fielder_e walker;
					vec3_t dir;
					float distance = track->arrow_dist_start;
					on_ground = true;
					walker.mass.r_position = pos;
					walker.set_transforms_dirty();
					track->align_actor_to_track(&walker);
					track->get_track_angles(&walker, &dir);
					if (to_start > to_end) {
						dir[1] += 180.0f;
						distance = track->arrow_dist_end;
					}
					yaw = dir[1] + 180.0f;
					ypr_2_cartes(&dir, dir);
					dir *= V_MIN(distance, V_MAX(to_start, to_end));
					track->constrain_track_move(&walker, &dir);
					ground = dir + pos;
				}
				pos[1] += 86.0f;
				hint = (hint_arrow_t *)mem_sys_alloc(sizeof(hint_arrow_t));
				hint->arrow = create_arrow(server, pos, 0.0f, on_ground, ground, yaw);
				hint->alpha = 0.0f;
				hint->target = target;
				hint->server = server;
				hint->track_end = end;
				if (hint->arrow)
					hint->arrow->refs++;
				hint_arrows->append(hint);
			}
			hint->visible = true;
		}
	}
}

void actor_player_e::update_hint_arrows()
{
	vptrlist_t::node_t *n = hint_arrows->get_first();
	while (n) {
		vptrlist_t::node_t *node = n;
		hint_arrow_t *hint = (hint_arrow_t *)n->ptr;
		if (hint->visible)
			hint->alpha += (float)server->loc_tdelta * 6.0f;
		else
			hint->alpha -= (float)server->loc_tdelta;
		hint->alpha = V_MIN(1.0f, V_MAX(0.0f, hint->alpha));
		hint->visible = false;
		n = n->next;
		if (hint->alpha <= 0.0f && hint->arrow) {
			hint->arrow->refs--;
			srv_kill(hint->server, hint->arrow);
			mem_sys_free(hint);
			hint_arrows->remove_pos(node);
		} else {
			unsigned char c = hint->alpha * 255.0f;
			hint->arrow->sprite.color = (c << 24) | (c << 16) | (c << 8) | c;
		}
	}
}

void actor_player_e::get_camera_shot(camera_shot_t *shot)
{
	camera_shot_t old = *shot;
	float part = __max(0.0f, __min(1.0f, 1.0f - camera_tolerance_time));
	camera_input_history->get_camera_offset(this, (float)server->loc_tdelta, &camera_lead, shot);
	actor_game_fielder_e::get_camera_shot(shot);
	float speed = __min(100.0f, camera_lead.length());
	shot->vertical_slack = player_cvars[19].value * speed;
	shot->horizontal_slack = player_cvars[20].value * speed * part;
	shot->vertical_slack *= part;
	if ((current_track || camera_track) && camera_track != current_track) {
		shot->duration = 0.0f;
		float distance = old.position.dist(shot->position);
		if (distance > camera_near || !track_enabled) {
			if (camera_track && current_track && !current_track->camera_trans)
				shot->blend_previous_shot = true;
			else
				shot->snap_to_shot = true;
			if (!(distance >= camera_far) && track_enabled)
				shot->duration = (distance - camera_near) / (camera_far - camera_near) * 1.5f;
			else
				shot->duration = 1.5f;
		}
	}
	if (current_track)
		camera_track = current_track;
	states[state_id]->camera(this, shot);
}

void actor_player_e::get_firing_dir(vec3_t *dir)
{
	update_transforms();
	states[state_id]->get_fire_dir(this, dir);
}

void actor_player_e::get_firing_origin(vec3_t *origin)
{
	update_transforms();
	states[state_id]->get_fire_origin(this, origin);
}

vec3_t actor_player_e::get_world_velocity()
{
	vec3_t v = mass.position_velocity + move_velocity + push_velocity;
	if (owner && (owner->type & 2))
		v += ((actor_base_e *)owner)->get_world_velocity();
	return v;
}

void actor_player_e::apply_acceleration(const vec3_t &acceleration)
{
	actor_game_fielder_e::apply_acceleration(acceleration);
	if (on_ground && (acceleration[0] != 0.0f || acceleration[2] != 0.0f))
		friction = 0.0f;
}

void actor_player_e::play_foot_contact(bool a1, colldesc_t *desc)
{
	vec3_t from, to, hit;
	float height = mass.dimensions[1];
	from = get_world_pos() + vec3_t(0.0f, height, 0.0f);
	to = get_world_pos();
	to[1] -= mass.dimensions[1] * 2.0f;
	material_t *data;
	if (state_id == 6) {
		data = material_get_data(material_name2idx("ladder"));
		if (!data)
			return;
	} else {
		if (!desc) {
			if (!phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.coll_matcher))
				return;
			vdatalist_t *history = phys_collide_history(server);
			if (!history || !history->get_first())
				return;
			desc = (colldesc_t *)vdatalist_t::get_data(history->get_first());
			if (!desc)
				return;
		}
		hit = desc->local_pos;
		if (!desc->entity || !(desc->entity->type & 0x100))
			return;
		data = material_get_data(desc->material_idx);
		if (!data)
			return;
	}
	game_material_t *material = (game_material_t *)data;
	if (!material)
		return;
	if (a1) {
		if ((float)server->loc_time - last_land_time > (double)0.3f) {
			material->play_footland(get_world_pos());
			mass.axial.inverse.mult_point(&hit);
			spawn_surface_dust(hit + vec3_t(-mass.dimensions[0], 0.0f, 0.0f), vec3_t(-1.0f, 0.0f, 0.0f), desc);
			spawn_surface_dust(hit + vec3_t(mass.dimensions[0], 0.0f, 0.0f), vec3_t(1.0f, 0.0f, 0.0f), desc);
			spawn_surface_dust(hit + vec3_t(0.0f, 0.0f, -mass.dimensions[2]), vec3_t(0.0f, 0.0f, -1.0f), desc);
			spawn_surface_dust(hit + vec3_t(0.0f, 0.0f, mass.dimensions[2]), vec3_t(0.0f, 0.0f, 1.0f), desc);
			last_land_time = server->loc_time;
		}
	} else {
		material->play_footstep(get_world_pos());
	}
}

void actor_player_e::take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (live_stats->power[1] > 0.0f && (source->type & 2) && (source->type_user & 0x20000))
		((actor_base_e *)source)->take_damage(2, 99999.0f, vec3_t(0.0f, 0.0f, 0.0f), this, this);
	if (type == 2) {
		if (additive_state == 4)
			return;
		if (state_id == 15 && source && (source->type & 2) && (source->type_user & 0x20))
			return;
	}
	if (is_suspended || field_ec0)
		return;
	if (type != 5 && (wm_get_input(0) != this || state_id == 0))
		return;
	if ((server->flags & 8) && !server->state) {
		net_send_u8(4, true);
		net_send(&type, sizeof(type), true);
		net_send(&damage, sizeof(damage), true);
		net_send(&direction, sizeof(direction), true);
	}
}

void actor_player_e::apply_damage(int type, float damage, const vec3_t &direction, entity_t *source, entity_t *owner)
{
	vec3_t dir = direction;
	int level = 0;
	game_state_t *state = game_module->state;
	if (state->has_mighty_duke > 0.0f)
		damage = hurt_scale * damage;
	float force = damage * 0.01f;
	memset(kick_hits, 0, sizeof(kick_hits));
	if (live_stats->health <= 0 || get_player_cvar(21) > 0.0f)
		level = 1;
	if (!draw_enabled || live_stats->power[1] > 0.0f)
		level = 2;
	for (vptrlist_t::node_t *n = damage_effects->get_first(); n && level < 2; n = n->next) {
		if (((damage_effect_t *)n->ptr)->get_damage_type() == type)
			level = 2;
	}
	if (type != 5) {
		if (dir.length_squared() < 0.001f)
			dir.set(0.0f, 0.0f, 1.0f);
		dir.normalize();
		dir.negate();
		cartes_2_ypr(&dir, dir);
		if (damage > 0.0f)
			add_forcefield_hit(dir);
	}
	if (rend_camera_matrix()) {
		vec3_t push;
		rend_camera_matrix()->mult_vector(&push, direction);
		push.negate();
		push.mul(force * 10000.0f);
		game_module->apply_joystick_force(push[0], push[1], 0.05f);
	}
	if (type == 5) {
		start_death_sequence(type, 0, -1.0f);
		return;
	}
	if (level == 0) {
		send_give_event(GIVE_HEALTH, 0, (int)-damage, true, false);
		play_event_sound(3, 0);
		if (state_id != 2) {
			float rest = live_stats->health - damage;
			if (rest <= 0.0f) {
				start_death_sequence(type, &direction, rest);
				apply_push(direction, 400);
			} else if (type == 0 || type == 1 || type == 2 || type == 9) {
				request_pain_anim(1);
				pain_weight = __min(1.0, damage * 0.05f + pain_weight);
			}
		}
	}
	if (live_stats->health > 0 && level < 2) {
		if (damage_effect_t::supports_damage_type(type)) {
			damage_effect_t *effect = new damage_effect_t;
			effect->init_effect(this, type, 1.5f);
			damage_effects->append(effect);
		}
	}
}

void actor_player_e::send_give_event(int type, int sub, int amount, bool show, bool sound)
{
	if ((server->flags & 8) && server->state == 0) {
		net_send_u8(3, true);
		net_send_u8(type, true);
		net_send_u8(sub, true);
		net_send_u16(amount, true);
		net_send_u8(show, true);
		net_send_u8(sound, true);
	}
}

void actor_player_e::apply_give_event(int type, int sub, int amount, bool show, bool sound)
{
	bool played = false;
	switch (type) {
	case 1:
		change_health(amount, show);
		break;
	case 2:
		change_ammo(amount, sub, show);
		break;
	case 3:
		give_weapon(sub, show);
		break;
	case 4:
		give_berserk(show);
		break;
	case 5:
		count_defused_bombs(amount, show);
		break;
	case 6:
		collect_nukes(amount, show);
		break;
	case 7:
		give_key(sub, show);
		break;
	case 8:
		give_forcefield(show);
		break;
	case 9:
		give_jetpack(show);
		break;
	case 10:
		raise_stat_limits(show);
		break;
	}
	if (type >= 0 && type < 32 && sound) {
		for (int i = 0; i < 4 && !played; i++) {
			if (pickup_sounds[type][i] && !snd_playing(pickup_sounds[type][i])) {
				snd_play(pickup_sounds[type][i]);
				played = true;
			}
		}
		if (!played && pickup_sounds[type][0])
			snd_play(pickup_sounds[type][0]);
	}
}

void actor_player_e::change_health(int amount, bool show)
{
	char text[64];
	if (live_stats->health <= 0)
		return;
	int health = live_stats->health;
	live_stats->health = __max(0, __min(999, health + amount));
	int change = live_stats->health - health;
	if (change != 0 && show) {
		if (amount > 0) {
			sprintf(text, "+%d", change);
			show_popup_text(text, 0xff00, -1.0f);
		} else if (amount > -100) {
			sprintf(text, "%d", change);
			show_popup_text(text, 0xff, -1.0f);
		}
	}
	if (live_stats->health >= 400 && live_stats->super_ego_bonus_claimed <= 0.0f) {
		if (show)
			show_popup_text("400 @@p_super_ego_high@@", 0xccffcc, -1.0f);
		send_give_event(GIVE_BERSERK, 0, 1, show, true);
		send_give_event(GIVE_AMMO, 0, 1000, show, true);
		send_give_event(GIVE_AMMO, 1, 1000, show, true);
		send_give_event(GIVE_AMMO, 2, 1000, show, true);
		live_stats->super_ego_bonus_claimed += 1.0f;
	} else if (live_stats->health >= 250 && live_stats->high_ego_bonus_claimed <= 0.0f) {
		if (show)
			show_popup_text("250 @@p_ego_high@@", 0x88ff88, -1.0f);
		send_give_event(GIVE_BERSERK, 0, 1, show, true);
		live_stats->high_ego_bonus_claimed += 1.0f;
	}
}

void actor_player_e::change_ammo(int amount, int sub, bool show)
{
	char text[64];
	int previous = live_stats->ammo[sub];
	int limit = (int)live_stats->max_ammo[sub];
	live_stats->ammo[sub] = limit < live_stats->ammo[sub] + amount ? limit : live_stats->ammo[sub] + amount;
	if (amount > 0) {
		if (show && live_stats->ammo[sub] > previous) {
			const char *name;
			if (sub == 0)
				name = "@@p_ammo@@";
			else if (sub == 1 && amount <= 1)
				name = "@@p_pipebomb@@";
			else if (sub == 1 && amount >= 2)
				name = "@@p_pipebombs@@";
			else
				name = "@@p_glopp@@";
			sprintf(text, "%d %s", live_stats->ammo[sub] - previous, name);
			show_popup_text(text, 0xffff, -1.0f);
		}
		if (sub == 1)
			live_stats->have_weapon[1] = true;
	}
}

void actor_player_e::give_weapon(int sub, bool show)
{
	bool change = get_player_cvar(26) > 0.0f;
	const char *text = 0;
	switch (sub) {
	case 0:
		if (!live_stats->have_weapon[0])
			text = "@@w_golden_eagle@@";
		live_stats->have_weapon[0] = true;
		send_give_event(GIVE_AMMO, 0, ammo_pack[0], show, false);
		if (show && change)
			cmd_execute("weap 0");
		break;
	case 5:
		if (!live_stats->have_weapon[2])
			text = "@@w_shotgun@@";
		live_stats->have_weapon[2] = true;
		send_give_event(GIVE_AMMO, 0, ammo_pack[0], show, false);
		if (show && change)
			cmd_execute("weap 2");
		break;
	case 1:
		if (!live_stats->have_weapon[3])
			text = "@@w_arifle@@";
		live_stats->have_weapon[3] = true;
		send_give_event(GIVE_AMMO, 0, ammo_pack[0], show, false);
		if (show && change)
			cmd_execute("weap 3");
		break;
	case 2:
		if (!live_stats->have_weapon[4])
			text = "@@w_gray@@";
		live_stats->have_weapon[4] = true;
		send_give_event(GIVE_AMMO, 2, ammo_pack[2], show, false);
		if (show && change)
			cmd_execute("weap 4");
		break;
	case 4:
		if (!live_stats->have_weapon[5])
			text = "@@w_rlauncher@@";
		live_stats->have_weapon[5] = true;
		send_give_event(GIVE_AMMO, 1, 1, show, false);
		if (show && change)
			cmd_execute("weap 5");
		break;
	case 3:
		if (!live_stats->have_weapon[6])
			text = "@@w_pcannon@@";
		live_stats->have_weapon[6] = true;
		send_give_event(GIVE_AMMO, 2, ammo_pack[2], show, false);
		if (show && change)
			cmd_execute("weap 6");
		break;
	}
	if (text && show)
		show_popup_text(text, 0xffff00, -1.0f);
}

void actor_player_e::give_berserk(bool show)
{
	live_stats->power[2] = max_power[2];
	if (show)
		show_popup_text("@@p_berserk@@", 0xffcc99, -1.0f);
	play_voice("double_damage", 1.5f, false, false);
}

void actor_player_e::raise_stat_limits(bool show)
{
	if (show) {
		show_popup_text("@@p_stats_up@@", 0xffcc99, 10.0f);
		show_popup_text("+1 @@p_max_pipebombs@@", 0xffffffff, 10.0f);
		show_popup_text("+10 @@p_max_glopp@@", 0xffffffff, 10.0f);
		show_popup_text("+5 @@p_max_ammo@@", 0xffffffff, 10.0f);
		show_popup_text("+2 @@p_max_ego@@", 0xffffffff, 10.0f);
	}
	live_stats->max_health += 2.0f;
	live_stats->max_ammo[0] += 5.0f;
	live_stats->max_ammo[1] += 1.0f;
	live_stats->max_ammo[2] += 10.0f;
}

void actor_player_e::count_defused_bombs(int amount, bool show)
{
	char text[64];
	if (!is_suspended && show && live_stats->bombs == 0.0f && (live_stats->keys[0] || live_stats->keys[1] || live_stats->keys[2]))
		play_voice("find_exit", 0.5f, false, false);
	live_stats->bombs += amount;
	if (show) {
		if (amount <= 1)
			sprintf(text, "@@p_bomb_diffused@@");
		else
			sprintf(text, "%d @@p_bombs_diffused@@", amount);
		show_popup_text(text, 0xffcc99, -1.0f);
	}
}

void actor_player_e::collect_nukes(int amount, bool show)
{
	char text[64];
	float left;
	def_pool_t *pool = game_module->get_def_pool(DEF_EPISODES);
	game_module->get_map_settings(server);
	int part = 0;
	int episode = game_module->get_world_episode(server, &part, 0);
	live_stats->nukes += amount;
	if (pool) {
		def_obj_t *def = pool->find("episode", episode);
		if (def) {
			int count = def->get_int("nukecount", part);
			if (count > 0 && live_stats->nukes - live_stats->counted_nukes >= count) {
				live_stats->counted_nukes += count;
				send_give_event(GIVE_POWERUP, 0, 0, true, true);
				goto done;
			}
		}
	}
	if (show) {
		if (amount <= 1)
			sprintf(text, "@@p_nuke@@");
		else
			sprintf(text, "%d @@p_nukes@@", amount);
		show_popup_text(text, 0xffcc99, -1.0f);
	}
done:
	game_state_t *state = game_module->state;
	float total = state->get_total(0, 2, &left);
	if (game_module->state->difficulty == 2 && total >= left && game_module->state->wozma_defeated <= 0.0f)
		cvar_get("g_dval6")->set("1");
}

void actor_player_e::give_key(int sub, bool show)
{
	if (!is_suspended && show && !live_stats->keys[sub] && live_stats->bombs > 0.0f)
		play_voice("find_exit", 0.5f, false, false);
	live_stats->keys[sub] = 1;
	if (show) {
		switch (sub) {
		case 0:
			show_popup_text("@@p_blue_key@@", 0xffcc99, -1.0f);
			break;
		case 1:
			show_popup_text("@@p_yellow_key@@", 0xffcc99, -1.0f);
			break;
		case 2:
			show_popup_text("@@p_red_key@@", 0xffcc99, -1.0f);
			break;
		}
	}
}

void actor_player_e::give_forcefield(bool show)
{
	live_stats->power[1] = max_power[1];
	if (show)
		show_popup_text("@@p_forcefield@@", 0xffcc99, -1.0f);
}

void actor_player_e::give_jetpack(bool show)
{
	live_stats->power[0] = max_power[0];
	if (show)
		show_popup_text("@@p_jetpack@@", 0xffcc99, -1.0f);
}

const char *actor_player_e::get_damage_effect_script(float *a1)
{
	if (live_stats->power[1] > 0.0f) {
		if (a1)
			*a1 = 1.0f;
		return "scripts/particles/damage_forcefield.sc";
	}
	return "scripts/particles/damage_blood.sc";
}

void actor_player_e::start_death_sequence(int type, const vec3_t *dir, float amount)
{
	vec3_t velocity = get_world_velocity();
	vec3_t push(0.0f, 0.0f, 0.0f);
	vec3_t facing;
	if (amount == -1.0f)
		amount = live_stats->health;
	if (type != 5)
		clear_movement(true);
	gravity_disabled = false;
	if (respawn_countdown <= 0.0f)
		set_state(0);
	mass.stop_matcher.deny_superset(2, 0x20, false);
	ypr_2_cartes(&facing, mass.c_rotation);
	if (dir) {
		push = *dir;
		push.normalize();
	}
	switch (type) {
	case 5:
		if (game_module->find_actor_camera(server))
			game_module->find_actor_camera(server)->set_camera_target(0);
		if (respawn_countdown <= 0.0f && draw_enabled) {
			if (amount > 0.0f && main_anim_state != 22)
				play_event_sound(6, 0);
			request_main_anim(22);
			respawn_countdown = 1.0f;
		}
		break;
	case 6:
		if (respawn_countdown <= 0.0f && draw_enabled) {
			play_event_sound(8, 0);
			request_main_anim(20);
			respawn_countdown = 1.0f;
		}
		break;
	default:
		if (type != 7 && type != 8 && type != 3 && amount < -20.0f && draw_enabled) {
			play_event_sound(7, 0);
			mass.physics = 0;
			if (held_weapon)
				held_weapon->draw_enabled = false;
			respawn_countdown = 3.0f;
			for (entity_base_t *child = child_list; child; child = child->next_in_context) {
				if ((child->type & 2) && (child->type_user & 0x8000))
					((object_e *)child)->mass.physics = 0;
			}
			if (atoi(cvar_get("g_gore")->get_value())) {
				draw_enabled = false;
				actor_gibs_e *gibs = (actor_gibs_e *)game_module->spawn_unsaved_entity(server, classname_actor_gibs, 0);
				if (gibs) {
					gibs->set_gib_type("duke");
					gibs->force_multiplier = 1.0f;
					gibs->amount_min = 15;
					gibs->amount_max = 20;
					gibs->size_min = 0.5f;
					gibs->size_max = 1.5f;
					gibs->flare_degree = 360.0f;
					gibs->spread = true;
					gibs->space.mulm(mass.dimensions, 1.5f);
					gibs->mass.r_position = get_world_pos();
					gibs->mass.position_velocity = velocity;
					gibs->init();
					game_module->apply_joystick_force(0.0f, -30000.0f, 0.3f);
				}
			} else {
				request_main_anim(20);
			}
		} else if (respawn_countdown <= 0.0f && draw_enabled) {
			play_event_sound(5, 0);
			vec3_t sum;
			sum.addm(facing, push);
			if (sum.length() < 0.1f)
				request_main_anim(21);
			else
				request_main_anim(20);
			respawn_countdown = 1.0f;
		}
		break;
	}
	pain_weight = 0.0f;
}

void actor_player_e::start_death(bool die)
{
	if (die)
		live_stats->health = -100;
	start_death_sequence(0, 0, -1.0f);
}

void actor_player_e::request_restart(bool a1)
{
	if (restart_requested || game_module->game->paused)
		return;
	restart_requested = true;
	if (game_module->game->demo_file)
		game_module->game->close_demo();
	if (held_weapon) {
		detach_actor(held_weapon);
		srv_kill(server, held_weapon);
	}
	held_weapon = 0;
	if (a1)
		game_module->game->map_reload_mode = 1;
	else
		game_module->game->map_reload_mode = 2;
}

void actor_player_e::set_checkpoint(const char *map, const char *name)
{
	int part;
	game_state_t *state = game_module->state;
	if (is_dead())
		return;
	game_module->get_world_episode(server, &part, 0);
	if (strcmp(state->checkpoint_map, map) || strcmp(state->checkpoint_name, name) || state->checkpoint_track == -1)
		game_module->show_hud_message("@@i_prgsaved@@", 6.0f);
	v_strncpy(state->checkpoint_map, map, sizeof(state->checkpoint_map));
	v_strncpy(state->checkpoint_name, name, sizeof(state->checkpoint_name));
	if (current_track)
		state->checkpoint_track = current_track->uid;
	else
		state->checkpoint_track = -1;
	state->reload_stats = state->stats;
	state->checkpoint_stats = state->stats;
}

void actor_player_e::request_weapon(int weapon)
{
	char script[1024] = { 0 };
	char bone_parent[256] = { 0 };
	char bone_child[256] = { 0 };
	char name[256] = { 'w', 'e', 'a', 'p', 'o', 'n', 0 };
	auto_weapon_index = -1;
	auto_switch_countdown = 0.0f;
	if (held_weapon && (is_suspended || live_stats->health <= 0 || state_id == 9))
		return;
	if (weapon < 0 || weapon >= 8 || !live_stats->have_weapon[weapon])
		return;
	if (held_weapon && held_weapon->weapon == weapon)
		return;
	if (pending_weapon && pending_weapon->weapon == weapon)
		return;
	((player_state_3_t *)states[3])->idle_time = 0;
	if (server->state == 0) {
		net_send_u8(2, true);
		net_send_u32(weapon, true);
	}
	def_pool_t *pool = game_module->get_def_pool(DEF_PLAYER);
	if (!pool)
		return;
	def_obj_t *def = pool->find("weap", weapon);
	if (def) {
		v_strncpy(script, def->get_value("script", -1), sizeof(script));
		v_strncpy(bone_parent, def->get_value("bone_parent", -1), sizeof(bone_parent));
		v_strncpy(bone_child, def->get_value("bone_child", -1), sizeof(bone_child));
		v_strncpy(name, def->get_value("name", -1), sizeof(name));
	}
	actor_weap_base_e *weap = (actor_weap_base_e *)game_module->spawn_unsaved_script(server, script, name);
	if (weap) {
		if (pending_weapon) {
			pending_weapon->disable_weapon_anims();
			detach_actor(pending_weapon);
			srv_kill(pending_weapon->server, pending_weapon);
		}
		pending_weapon = weap;
		attach_actor(bone_parent, bone_child, pending_weapon);
		pending_weapon->weapon = weapon;
		if (!is_suspended && pending_weapon->get_classname() != classname_actor_weap_x3000 && !game_module->state->weapon_spawned_once[weapon])
			play_voice(pending_weapon->name, 1.0f, false, false);
		game_module->state->weapon_spawned_once[weapon] = 1;
	}
	if (held_weapon)
		held_weapon->command &= ~1;
}

const char *actor_player_e::get_classname()
{
	return classname_actor_player;
}

const char *actor_player_e::get_shadow_script()
{
	return "scripts/particles/decal_shadow_plyr.sc";
}

void actor_player_e::finish_weapon_change()
{
	if ((!held_weapon && pending_weapon) || (!is_suspended && live_stats->health > 0 && pending_weapon && state_id != 9)) {
		if (!held_weapon || !(held_weapon->status & 1)) {
			if (held_weapon) {
				if (weapon_change_sound)
					snd_play(weapon_change_sound);
				held_weapon->disable_weapon_anims();
				detach_actor(held_weapon);
				srv_kill(held_weapon->server, held_weapon);
			}
			held_weapon = pending_weapon;
			pending_weapon = 0;
			if (live_stats)
				live_stats->weapon = held_weapon->weapon;
			held_weapon->command |= 1;
			restart_anims = true;
		}
	}
	if (!held_weapon)
		request_weapon(live_stats->weapon);
}

void actor_player_e::touch(colldesc_t *desc)
{
	float ratio = get_world_velocity().length() / get_player_cvar(0);
	actor_game_fielder_e::touch(desc);
	if (desc->entity && (desc->entity->type & 0x1000000) && !touched_movers->find_ptr_try(desc->entity, 0))
		touched_movers->append(desc->entity);
	if (desc->entity && (desc->entity->type & 0x200000) && (desc->entity->type_user & 0x400) && get_world_velocity().length_squared() > 0.001f) {
		double now = server->loc_time;
		if (now - last_dust_check_time > 1.0f - ratio + 0.1f) {
			tmatcher_t match;
			match.reset_rules(false);
			match.accept_superset(0x200000, 0x400, true);
			colldesc_t *hit = phys_ray_test(server, get_world_pos() + vec3_t(0.0f, mass.dimensions[1], 0.0f),
				get_world_pos() - vec3_t(0.0f, mass.dimensions[1] * 2.0f, 0.0f), &match, &match);
			if (hit) {
				mass.axial.inverse.mult_point(&hit->local_pos);
				spawn_surface_dust(hit->local_pos + vec3_t(0.0f, 0.0f, ratio * mass.dimensions[2]), vec3_t(0.0f, 0.0f, -1.0f), desc);
			}
			last_dust_check_time = server->loc_time;
		}
	}
	if (mass.stop_matcher.validate(desc->entity))
		boost_block_time = jump_start_time;
	states[state_id]->touch(this, desc);
}

void actor_player_e::block(object_e *blocker, object_e *blocked)
{
	actor_base_e::block(blocker, blocked);
	if (blocker != blocked && (blocker->type & 0x200000)) {
		mover_adv_e *mover = (mover_adv_e *)blocker;
		if (mover->type_user & 8) {
			if (mover->type_user & 0x10)
				mover = (mover_adv_e *)mover->path;
			if (mover->when_blocked == 0 && draw_enabled)
				start_death(true);
		}
	}
}

void actor_player_e::apply_push(vec3_t push, int speed)
{
	if (mass.position_velocity[1] > 0.0f && push[1] > 0.0f)
		push[1] = 0.0f;
	push_velocity = push;
	push_velocity[1] = push_velocity[1] < 0.0f ? 0.0f : push_velocity[1];
	push_velocity.normalize();
	push_velocity.mul((float)speed);
	if (push_velocity[1] > 0.0f)
		push_anim_request = 2;
	else
		push_anim_request = 1;
}

void actor_player_e::add_forcefield_hit(vec3_t point)
{
	entity_base_t *child = child_list;
	actor_forcefield_e *shield = 0;
	if (live_stats->power[1] > 0.0f) {
		while (!shield && child) {
			if ((child->type & 2) && (child->type_user & 0x8000))
				shield = (actor_forcefield_e *)child;
			child = child->next_in_context;
		}
		if (shield)
			shield->add_hit(&point);
	}
}

void actor_player_e::c_handler()
{
	double dt = server->loc_tdelta;
	actor_game_fielder_e::c_handler();
	update_player_cvars();
	update_powers();
	decay_excess_health();
	finish_weapon_change();
	update_damage_effects();
	if (game_module->state->respawn_state > 0 && state_id != 4)
		track_enabled = true;
	states[state_id]->think(this);
	update_move_velocity();
	update_spine_bend();
	update_animations();
	can_be_seen = 1;
	in_funk_area = false;
	process_active_areas(2);
	update_footsteps();
	update_hint_arrows();
	update_camera_input();
	clear_touched_movers();
	old_physics_velocity = mass.position_velocity;
	live_stats->time += dt;
	if (event_sound_channels[1])
		snd_position(event_sound_channels[1], get_world_pos());
	friction = __min(1.0, friction + dt * 2.0);
	check_attached_touches();
	update_popup_text();
	if (!is_suspended && field_ecc > 0)
		field_ecc--;
	if (voice_countdown > 0.0f) {
		voice_countdown -= (float)server->loc_tdelta;
		if (voice_countdown <= 0.0f) {
			voice_countdown = 0.0f;
			play_voice(pending_voice.get_text(), 0.0f, voice_is_path, force_pending_voice);
		}
	}
	if (get_damage_effect_time_left() > 0.8f && has_burn_effect() && !is_event_sound_playing(0)) {
		play_event_sound(4, 0);
		request_pain_anim(1);
		pain_weight = __min(1.0f, pain_weight + 0.25f);
	}
	if (get_player_cvar(23) > 0.0f && state_id != 16)
		set_state(16);
	else if (get_player_cvar(24) > 0.0f && state_id != 17)
		set_state(17);
	else if (get_player_cvar(24) == 0.0f && get_player_cvar(23) == 0.0f && (state_id == 17 || state_id == 16))
		set_state(3);
	if (live_stats->power[2] > 0.0f && !snd_playing(berserk_sound))
		snd_play(berserk_sound);
	else if (live_stats->power[2] <= 0.0f && snd_playing(berserk_sound))
		snd_stop(berserk_sound);
	popup_height_offset = __min(0.0f, popup_height_offset + (float)server->loc_tdelta * 50.0f);
	if (auto_weapon_index != -1) {
		auto_switch_countdown -= (float)server->loc_tdelta;
		if (auto_switch_countdown <= 0.0f)
			request_weapon(auto_weapon_index);
	}
	if ((input_bits & 0x80) && !(old_input_bits & 0x80) && held_weapon && held_weapon->weapon != 1 && (main_anim_state == 4 || !detonate_pipebombs())) {
		if (live_stats->ammo[1] > 0) {
			request_weapon(1);
			if (held_weapon && pending_weapon && pending_weapon->get_classname() == classname_actor_weap_pbomb)
				((actor_weap_pbomb_e *)pending_weapon)->next_weapon = held_weapon->weapon;
		} else if (!is_suspended) {
			play_voice("no_pipebomb", 0.5f, false, false);
		}
	}
	if (!draw_enabled && held_weapon)
		held_weapon->draw_enabled = false;
	update_zoom();
	cycle_weapon();
	update_spawn_and_death_fades();
}

void actor_player_e::handle_ai_request(double time, unsigned char type)
{
	scan_for_monsters();
	double now = server->loc_time;
	schedule_ai_request(now + 0.25f, 6);
}

float actor_player_e::get_damage_effect_time_left()
{
	float level = 0.0f;
	for (vptrlist_t::node_t *n = damage_effects->get_first(); n; n = n->next) {
		damage_effect_t *effect = (damage_effect_t *)n->ptr;
		level = V_MAX(level, effect->time);
	}
	return level;
}

bool actor_player_e::has_burn_effect()
{
	bool found = false;
	for (vptrlist_t::node_t *n = damage_effects->get_first(); n; n = n->next) {
		if (((damage_effect_t *)n->ptr)->get_damage_type() != 2)
			found = true;
	}
	return found;
}

void actor_player_e::update_spawn_and_death_fades()
{
	double dt = server->loc_tdelta;
	if (wm_get_object(0) && wm_get_object(0)->server == server && game_module->game->map_entry_step == 0xff && !spawn_fade_done && !is_dead()) {
		float fade = game_module->get_black_fade();
		if (fade > 0.0f) {
			fade -= (float)dt * (1.0f / fade_time);
			fade = __min(1.0f, __max(0.0f, fade));
			game_module->set_black_fade(fade, false, false);
			if (fade <= 0.0f) {
				if (game_module->state->respawn_state > 0) {
					if (!is_suspended && field_ecc == -1)
						play_voice("respawn", 0.0f, false, false);
					game_module->state->reload_stats = game_module->state->stats;
					game_module->state->respawn_state = 0;
				}
				spawn_fade_done = true;
			}
		}
	}
	if (is_dead() && state_id != 2 && server == game_module->game->world) {
		if (main_anim_state == 20) {
			if (skmod_get_time() - skmod_get_anim_parm(model_inst, main_anims[0], 0) > 1.7f && !played_bodyfall) {
				play_event_sound(15, 1);
				played_bodyfall = true;
			}
		} else if (main_anim_state == 21) {
			if (skmod_get_time() - skmod_get_anim_parm(model_inst, main_anims[0], 0) > 0.6f && !played_bodyfall) {
				play_event_sound(15, 1);
				played_bodyfall = true;
			}
		}
		if (((main_anim_state == 20 || main_anim_state == 21) && skmod_anim_finished(model_inst, main_anims[0])) || (main_anim_state != 20 && main_anim_state != 21)) {
			respawn_countdown -= dt;
			if (game_module->get_black_fade() == 1.0f)
				request_restart(true);
			else if (respawn_countdown <= fade_time)
				game_module->set_black_fade(1.0f - respawn_countdown / fade_time, false, false);
		}
	}
}

void actor_player_e::clear_touched_movers()
{
	touched_movers->remove_all();
}

void actor_player_e::check_attached_touches()
{
	vec3_t pos = get_world_pos();
	if (owner && !(owner->type & 0x100) && vec3_cmp(old_world_position, pos) == 1) {
		colldesc_t *hit = phys_bound_test(server, old_world_position, pos, mass.dimensions, &mass.stop_matcher, &mass.coll_matcher);
		if (hit) {
			touch(hit);
			object_e *other = (object_e *)hit->entity;
			hit->entity = this;
			other->touch(hit);
		}
	}
}

void actor_player_e::scan_for_monsters()
{
	vec3_t line[2];
	line[0] = vec3_t(0.0f, 0.0f, 0.0f);
	line[1] = vec3_t(0.0f, 0.0f, 1.0f);
	mass.axial.matrix.mult_point(&line[0]);
	mass.axial.matrix.mult_vector(&line[1]);
	float range = game_module->clip_ray_to_view_sides(line[0], line[1], 5000.0f);
	monst_base_e *monst;
	spawn_search("s=%d?t=%d?g=%d", sid, 2, 0x20);
	while ((monst = (monst_base_e *)spawn_search_get()) != 0) {
		if (monst->health > 0.0f && !monst->flags.shrunk && monst->is_view_active) {
			vec3_t delta;
			delta = monst->get_world_pos() - get_world_pos();
			if (delta.length_squared() < range * range) {
				mass.axial.inverse.mult_vector(&delta);
				delta.normalize();
				vec3_t forward = vec3_t(0.0f, 0.0f, 1.0f);
				if (vec3_dot(delta, forward) > 0.707f) {
					colldesc_t *hit = phys_ray_test(server, get_world_pos(), monst->get_world_pos(), &mass.stop_matcher, &mass.stop_matcher);
					if (hit && hit->entity == monst && !monst->flags.bit_30) {
						if (!seen_monsters->find_ptr_try((char *)monst + monst->uid, 0)) {
							game_module->get_ai_server(server)->monster_seen(monst, 0);
							seen_monsters->append((char *)monst + monst->uid);
						}
					}
				}
			}
		}
	}
	spawn_search_stop();
}

void actor_player_e::show_popup_text(const char *text, unsigned long color, float duration)
{
	char buffer[1024];
	popup_text_t *popup = create_popup();
	if (duration <= 0.0f)
		duration = 4.0f;
	if (popup) {
		popup->pos.set(0.0f, popup_height_offset + 48.0f, -10.0f);
		mass.axial.matrix.mult_point(&popup->pos);
		sprintf(buffer, "<FONT FACE=help.font XSCALE=0.25 YSCALE=0.25><COLOR VALUE=%%08X><ALIGN HSTYLE=CENTER VSTYLE=CENTER>%s</ALIGN></FONT>", text);
		v_strncpy(popup->text, buffer, sizeof(popup->text) - 1);
		popup->width = 640.0f;
		popup->height = 480.0f;
		popup->alpha = 1.0f;
		popup->color = color;
		popup->duration = duration;
		popup_height_offset -= 10.0f;
	}
}

void actor_player_e::update_popup_text()
{
	char buffer[1024];
	vptrlist_t::node_t *node;
	for (node = popups.get_first(); node; node = node->next) {
		popup_text_t *popup = (popup_text_t *)node->ptr;
		if (popup) {
			ui_text_e *window = (ui_text_e *)popup->window->find_view_by_id(1);
			if (window) {
				float duration = popup->duration;
				float alpha = popup->alpha;
				if (alpha < 0.25f)
					alpha *= 4.0f;
				else
					alpha = 1.0f;
				popup->pos[1] += 80.0 * get_tdelta() * (1.0f / duration);
				popup->alpha -= get_tdelta() * (1.0f / duration);
				sprintf(buffer, popup->text, ((int)(alpha * 255.0f) << 24) | (popup->color & 0xffffff));
				window->text.set(buffer);
				window->on_view_changed(true);
			}
		}
	}
	node = popups.get_first();
	while (node) {
		popup_text_t *popup = (popup_text_t *)node->ptr;
		if (popup->alpha <= 0.0f) {
			remove_popup(popup);
			node = popups.get_first();
		} else {
			node = node->next;
		}
	}
}

int actor_player_e::comment_on_monster(entity_t *monst, int kind)
{
	char voice[256] = { 0 };
	char name[16];
	const char *prefix;
	int score = 0;
	float delay = 0.8f;
	def_pool_t *pool = game_module->get_def_pool(DEF_PLAYER);
	def_obj_t *def = pool ? pool->find("player_voices", -1) : 0;
	switch (kind) {
	case 0:
	case 2:
		if (kind == 0) {
			prefix = "see_";
			delay = 0.4f;
		} else {
			prefix = "kill_";
			delay = 0.8f;
		}
		v_strncpy(name, monst->get_classname(), 15);
		name[12] = 0;
		sprintf(voice, "%s%s", prefix, name);
		if (rand() % 6 == 0 || !def || !def->find(voice, 0)) {
			if (((monst_base_e *)monst)->flags.explodes)
				sprintf(voice, "%smonst_mech", prefix);
			else
				sprintf(voice, "%smonst_mutant", prefix);
		}
		score = kind == 0 ? 8 : 4;
		break;
	case 5:
		strcpy(voice, "kill_many");
		score = 4;
		delay = 0.8f;
		break;
	case 3:
		strcpy(voice, "gib_monst");
		score = 3;
		delay = 0.8f;
		break;
	case 4:
		strcpy(voice, "gib_pipebomb");
		score = 19;
		delay = 0.8f;
		break;
	}
	if (!is_suspended && voice[0])
		play_voice(voice, delay, false, false);
	return score;
}

void actor_player_e::queue_auto_weapon_switch(actor_weapon_e *gun)
{
	int weapon = gun->weapon;
	int best = -1;
	int step = -1;
	if (auto_weapon_index != -1 || get_player_cvar(26) <= 0.0f)
		return;
	if (weapon == 0)
		step = 1;
	while (step != 0 && best == -1) {
		int next = weapon + step;
		weapon = next;
		if (next < 0 || next >= 8)
			break;
		if (live_stats->have_weapon[weapon] && weapon != 1 && weapon != 4 && live_stats->ammo[weapon_ammo[weapon]] >= weapon_shot_ammo[weapon])
			best = weapon;
		if (weapon == 0 || weapon >= 7) {
			if (step >= 0)
				break;
			step = 1;
		}
	}
	if (best == -1) {
		if (!live_stats->have_weapon[4] || live_stats->ammo[weapon_ammo[4]] < weapon_shot_ammo[4])
			return;
		best = 4;
	}
	auto_weapon_index = best;
	auto_switch_countdown = 0.5f;
}

void actor_player_e::update_animations()
{
	int i, j, n, count;
	double delta = server->loc_tdelta;
	double now = server->loc_time;
	bool dead = false;
	if (is_suspended)
		dead = true;
	if ((state_id == 7 || !dead) && (restart_anims || main_anim_state != wanted_main_anim_state)) {
		played_bodyfall = false;
		anim_fade_start = now;
		i = 0;
		while (i < 12 && fading_anims[i])
			skmod_remove_anim(model_inst, fading_anims[i++]);
		memset(fading_anims, 0, sizeof(fading_anims));
		i = 0;
		float remaining = states[state_id]->get_anim_time_left(model_inst, transition_anims);
		while (i < 12 && transition_anims[i])
			skmod_remove_anim(model_inst, transition_anims[i++]);
		memset(transition_anims, 0, sizeof(transition_anims));
		n = 0;
		i = 0;
		while (i < 12 && main_anims[i]) {
			if (wanted_main_anim_state != main_anim_state && !skip_anim_blend && skmod_get_anim_parm(model_inst, main_anims[i], 3) == loop_forever)
				fading_anims[n++] = main_anims[i++];
			else
				skmod_remove_anim(model_inst, main_anims[i++]);
		}
		memset(main_anims, 0, sizeof(main_anims));
		count = player_anims.anim_count(wanted_main_anim_state);
		int old_count = player_anims.anim_count(main_anim_state);
		main_anim_priority = 0.0f;
		for (n = 0, i = 0; n < 12 && i < count; i++) {
			anim_desc_t *anim = player_anims.get_anim(wanted_main_anim_state, i);
			if (states[state_id]->start_anim(this, anim, n)) {
				main_anim_priority = V_MAX(main_anim_priority, anim->priority);
				for (j = 0; j < old_count; j++) {
					if (player_anims.get_anim(main_anim_state, j)->anim == anim->anim)
						skmod_set_anim_parm(model_inst, main_anims[n], 6, 0.0);
				}
				if (skip_anim_blend) {
					skmod_set_anim_parm(model_inst, main_anims[n], 6, 0.0);
					skmod_set_anim_parm(model_inst, main_anims[n], 4, 1.0);
				}
				n++;
			}
		}
		count = player_anims.transition_count(main_anim_state, wanted_main_anim_state);
		old_count = player_anims.transition_count(old_main_anim_state, main_anim_state);
		if (count > 0 && (!old_count || remaining <= 0.0f)) {
			player_anims.find_transition(main_anim_state, wanted_main_anim_state);
			for (i = 0; i < __min(count, 12); i++) {
				anim_desc_t *anim = player_anims.transition_anim(main_anim_state, wanted_main_anim_state, i);
				states[state_id]->start_transition(this, anim, 0);
			}
		}
		old_main_anim_state = main_anim_state;
		main_anim_state = wanted_main_anim_state;
		footstep_clock = server->loc_time;
		if (skip_anim_blend && held_weapon && held_weapon->cur_anim) {
			skmod_remove_anim(model_inst, held_weapon->cur_anim);
			held_weapon->cur_anim = 0;
		}
		skip_anim_blend = false;
	}
	if (!is_suspended && (restart_anims || additive_state != wanted_additive_state)) {
		additive_fade_start = now;
		i = 0;
		while (i < 12 && fading_additive_anims[i])
			skmod_remove_anim(model_inst, fading_additive_anims[i++]);
		memset(fading_additive_anims, 0, sizeof(fading_additive_anims));
		n = 0;
		i = 0;
		while (additive_anims[i] && i < 12) {
			if (skmod_get_anim_parm(model_inst, additive_anims[i], 3) == loop_forever)
				fading_additive_anims[n++] = additive_anims[i++];
			else
				skmod_remove_anim(model_inst, additive_anims[i++]);
		}
		memset(additive_anims, 0, sizeof(additive_anims));
		count = player_anims_add.anim_count(wanted_additive_state);
		n = 0;
		for (i = 0; i < __min(count, 12); i++) {
			anim_desc_t *anim = player_anims_add.get_anim(wanted_additive_state, i);
			if (states[state_id]->start_additive(this, anim, n))
				n++;
		}
		old_additive_state = additive_state;
		additive_state = wanted_additive_state;
	}
	if (!is_suspended && pain_state != wanted_pain_state) {
		i = 0;
		while (i < 12 && pain_anims[i])
			skmod_remove_anim(model_inst, pain_anims[i++]);
		memset(pain_anims, 0, sizeof(pain_anims));
		n = 0;
		count = player_anims_pain.anim_count(wanted_pain_state);
		for (i = 0; i < __min(count, 12); i++) {
			anim_desc_t *anim = player_anims_pain.get_anim(wanted_pain_state, i);
			if (states[state_id]->start_pain(this, anim, n))
				n++;
		}
		old_pain_state = pain_state;
		pain_state = wanted_pain_state;
	}
	i = 0;
	float weight = __min(1.0, __max(0.0, 1.0 - (now - anim_fade_start) / 0.1f));
	if (game_module->game->map_entry_step != 0xff)
		weight = 0.0f;
	for (; i < 12 && fading_anims[i]; i++) {
		float old_weight = skmod_get_anim_parm(model_inst, fading_anims[i], 4);
		if (weight > 0.0f)
			skmod_set_anim_parm(model_inst, fading_anims[i], 4, __min(old_weight, weight));
		else {
			skmod_remove_anim(model_inst, fading_anims[i]);
			fading_anims[i] = 0;
		}
	}
	i = 0;
	weight = __min(1.0, __max(0.0, 1.0 - (now - additive_fade_start) / 0.1f));
	if (game_module->game->map_entry_step != 0xff)
		weight = 0.0f;
	for (; i < 12 && fading_additive_anims[i]; i++) {
		float old_weight = skmod_get_anim_parm(model_inst, fading_additive_anims[i], 4);
		if (weight > 0.0f)
			skmod_set_anim_parm(model_inst, fading_additive_anims[i], 4, __min(old_weight, weight));
		else {
			skmod_remove_anim(model_inst, fading_additive_anims[i]);
			fading_additive_anims[i] = 0;
		}
	}
	i = 0;
	pain_weight = __max(0.0, pain_weight - delta);
	for (; i < 12 && pain_anims[i]; i++) {
		if (pain_weight > 0.0f)
			skmod_set_anim_parm(model_inst, pain_anims[i], 4, pain_weight);
		else {
			skmod_remove_anim(model_inst, pain_anims[i]);
			pain_anims[i] = 0;
		}
	}
	if (pain_weight <= 0.0f)
		request_pain_anim(0);
	for (i = 0; i < 12; i++) {
		if (transition_anims[i] && skmod_anim_finished(model_inst, transition_anims[i])) {
			skmod_remove_anim(model_inst, transition_anims[i]);
			transition_anims[i] = 0;
		}
	}
	restart_anims = false;
}

void actor_player_e::update_spine_bend()
{
	float dt = server->loc_tdelta;
	float bend = 0.0f;
	if (main_anim_state == 3 && held_weapon && (held_weapon->status & 2)) {
		if (live_stats->weapon != 6)
			bend = 22.0f;
		else
			bend = 11.0f;
	}
	if (main_anim_state == 3 && additive_state == 2)
		bend = 22.0f;
	float value;
	if (bend > 0.0f)
		value = spine_bend + dt * 230.0f;
	else
		value = spine_bend - dt * 100.0f;
	spine_bend = __max(0.0f, __min(value, bend));
	if (spine_bend != 0.0f) {
		if (!spine_pose) {
			spine_pose = skmod_open_pose(1);
			if (spine_pose) {
				skmod_set_pose_bone_name(spine_pose, 0, "Bip01 Spine1");
				skmod_copy_pose_bones(spine_pose, model_inst);
			}
		}
		if (!spine_pose_anim && spine_pose) {
			spine_pose_anim = skmod_add_pose_animation(model_inst, spine_pose, loop_forever);
			skmod_anim_priority(model_inst, spine_pose_anim, 1000.0);
		}
		skmod_set_pose_rotation(spine_pose, 0, vec3_t(0.0f, spine_bend, 0.0f), 0);
	} else if (spine_pose_anim) {
		skmod_rmv_pose_animation(model_inst, spine_pose_anim);
		spine_pose_anim = 0;
	}
}

void actor_player_e::update_player_cvars()
{
	int i;
	for (i = 0; i < 27; i++) {
		if (!player_cvars[i].cvar)
			player_cvars[i].cvar = cvar_get(player_cvars[i].name);
	}
	for (i = 0; i < 27; i++) {
		if (player_cvars[i].cvar && (player_cvars[i].cvar->changed || player_cvars[i].value <= -1.0f)) {
			player_cvars[i].value = atof(player_cvars[i].cvar->value);
			player_cvars[i].cvar->changed = false;
		}
	}
	mass.stair_height = player_cvars[6].value;
}

void actor_player_e::update_move_velocity()
{
	float dt = get_tdelta();
	float now = get_time();
	vec3_t previous = move_velocity;
	bool ground = on_ground;
	float rate;
	if (get_player_cvar(22) > 0.0f)
		ground = true;
	if (ground && wanted_move_velocity.length_squared() < 0.0001)
		rate = get_player_cvar(11) * friction_scale;
	else if (state_id == 10 && wanted_move_velocity.length_squared() < 0.0001)
		rate = get_player_cvar(11) * friction_scale;
	else if (ground)
		rate = get_player_cvar(10) * friction_scale;
	else if (wanted_move_velocity.length_squared() < 0.0001)
		rate = get_player_cvar(9);
	else
		rate = get_player_cvar(8);
	if (main_anim_state == 2) {
		float time = now - step_start_time;
		if (states[state_id]->get_anim_time_left(model_inst, main_anims) <= 0.0f)
			request_main_anim(1);
		else if (time > 0.11f)
			wanted_move_velocity.reset();
	}
	vec3_t v[2];	// direction of the change, next value
	v[0] = wanted_move_velocity - move_velocity;
	v[0].normalize();
	vec3_t accel = v[0] * rate;
	v[1] = move_velocity + accel * dt;
	if ((v[1] - move_velocity).length_squared() > (wanted_move_velocity - move_velocity).length_squared()) {
		if (move_velocity.length_squared() > 0.0001f && move_velocity.length_squared() < 0.0001f)
			send_player_transform();
		move_velocity = wanted_move_velocity;
	} else {
		move_velocity = v[1];
	}
	if (push_velocity.length_squared() > 0.0f) {
		v[0] = push_velocity;
		v[0].normalize();
		v[0].negate();
		v[1] = push_velocity + v[0] * 800.0f * dt;
		float left = (v[1] - push_velocity).length_squared();
		if (push_velocity.length_squared() < left) {
			push_velocity.reset();
			push_end_time = server->loc_time;
		} else {
			push_velocity = v[1];
		}
	}
	if (move_velocity.length_squared() > 0.0001) {
		move_along_ground(move_velocity * (float)server->loc_tdelta);
		previous.normalize();
		v[0] = move_velocity;
		v[0].normalize();
		if ((previous + v[0]).length() > 1.0f)
			steady_move_time += dt;
		else
			steady_move_time = 0.0f;
		if (now - jump_start_time > 2.0f && steady_move_time > 0.75f)
			camera_tolerance_time += dt;
	} else {
		camera_tolerance_time = 0.0f;
		steady_move_time = 0.0f;
	}
}

void actor_player_e::update_footsteps()
{
	float now = server->loc_time;
	if (wm_get_object(0) && wm_get_object(0)->server != server)
		return;
	if (game_module->get_black_fade() == 1.0f)
		return;
	if (!on_ground && state_id != 6)
		return;
	if (!main_anims[0])
		return;
	float period;
	switch (main_anim_state) {
	case 3:
		period = 0.45f;
		break;
	case 10:
	case 11:
		period = 0.25f;
		break;
	default:
		return;
	}
	if (now - footstep_clock > period) {
		play_foot_contact(false, 0);
		footstep_clock = now - (now - footstep_clock - period);
	}
}

void actor_player_e::physics()
{
	friction_scale = 1.0f;
	process_active_areas(4);
	friction_scale = __max(0.0, __min(1.0, friction_scale));
	if (!gravity_disabled && mass.position_velocity[1] <= -player_cvars[12].value) {
		apply_acceleration(vec3_t(0.0f, -mass.position_velocity[1], 0.0f));
		apply_acceleration(vec3_t(0.0f, -player_cvars[12].value, 0.0f));
		camera_input_history->add(this, player_cvars[12].value * -0.6f);
	}
	camera_input_history->add(this, 0.0f);
	states[state_id]->physics(this);
	old_world_position = get_world_pos();
}

void actor_player_e::process_active_areas(int type_user_bits)
{
	entity_proc_t *old_server = server;
	spawn_search("s=%d?t=%d?Y=%d", sid, 0x20, type_user_bits);
	for (entity_t *e = spawn_search_get(); e && server == old_server; e = spawn_search_get()) {
		if (((area_active_e *)e)->area_active.value)
			((area_active_e *)e)->handle_actor(this);
	}
	spawn_search_stop();
}

void actor_player_e::process_input(int slot)
{
	unsigned int input = 0;
	if (slot < 0)
		return;
	old_input_bits = input_bits;
	if ((server->flags & 8) && !server->state) {
		if (inp_impulse_value(0x69, slot) != 0.0f)
			input |= 4;
		if (inp_impulse_value(0x6a, slot) != 0.0f)
			input |= 0x20;
		if (inp_impulse_value(0x6b, slot) != 0.0f)
			input |= 0x40;
		if (inp_impulse_value(0x6c, slot) != 0.0f)
			input |= 0x80;
		if (inp_impulse_value(0x6f, slot) != 0.0f)
			input |= 0x400;
		if (inp_impulse_value(0x70, slot) != 0.0f)
			input |= 0x800;
		if (inp_impulse_value(0x6d, slot) != 0.0f)
			input |= 0x100;
		if (inp_impulse_value(0x6e, slot) != 0.0f)
			input |= 0x200;
		if (wait_for_action_release) {
			if (input == 0)
				wait_for_action_release = false;
			else
				input = 0;
		}
		if (inp_impulse_value(0x65, slot) != 0.0f)
			input |= 1;
		if (inp_impulse_value(0x66, slot) != 0.0f)
			input |= 2;
		if (inp_impulse_value(0x67, slot) != 0.0f)
			input |= 8;
		if (inp_impulse_value(0x68, slot) != 0.0f)
			input |= 0x10;
		if (main_anim_state == 2 && !(old_input_bits & 1))
			input &= ~1;
		if (main_anim_state == 2 && !(old_input_bits & 2))
			input &= ~2;
		if (state_id == 3 && use_requested) {
			input |= 8;
			use_requested = false;
		}
		if (input != input_bits) {
			net_send_u8(1, true);
			net_send(&input, sizeof(input), true);
			send_player_transform();
		}
	}
}

void actor_player_e::update_local_transforms()
{
	actor_game_fielder_e::update_local_transforms();
	mass.axial.rotate(extra_rotation);
}

void actor_player_e::draw(const vec3_t &camera)
{
	vptrlist_t::node_t *n = damage_effects->get_first();
	if (state_id == 17)
		return;
	actor_game_fielder_e::draw(camera);
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	while (n) {
		((damage_effect_t *)n->ptr)->draw_effect(camera, server->loc_tdelta);
		n = n->next;
	}
	rend_pop();
	if (game_module->get_debug_level()) {
		camera_shot_t shot;
		matrix_t matrix;
		vec3_t line[3];
		rend_set_projection_type((projection_mode_t)1);
		if (current_track)
			current_track->build_camera_shot(this, &shot);
		rend_line_plain(0xffff00, shot.rotation + vec3_t(0.0f, -10.0f, 0.0f), shot.rotation + vec3_t(0.0f, 10.0f, 0.0f));
		rend_line_plain(0xffff00, shot.rotation + vec3_t(-10.0f, 0.0f, 0.0f), shot.rotation + vec3_t(10.0f, 0.0f, 0.0f));
		rend_line_plain(0xffff00, shot.rotation + vec3_t(0.0f, 0.0f, -10.0f), shot.rotation + vec3_t(0.0f, 0.0f, 10.0f));
		matrix.unify();
		matrix.translate(mass.r_position);
		matrix.rotate(mass.c_rotation);
		line[0] = vec3_t(0.0f, mass.dimensions[1], -mass.dimensions[2]);
		matrix.mult_point(&line[0]);
		line[1] = line[0] + mass.position_velocity;
		rend_line_plain(0xa0, line[0], line[1]);
		line[1] = line[0] + move_velocity;
		rend_line_plain(0xa000, line[0], line[1]);
	}
}

void actor_player_e::turn_on_flashlight()
{
	if (flashlight)
		((flashlight_e *)flashlight)->activate.send(sid, uid, 1);
}

void actor_player_e::turn_off_flashlight()
{
	if (flashlight)
		((flashlight_e *)flashlight)->activate.send(sid, uid, 0);
}

void actor_player_e::teleport_to(const vec3_t &position, const vec3_t &rotation)
{
	clear_movement(true);
	actor_game_fielder_e::teleport_to(position, rotation);
	if (main_anim_state != 18) {
		set_state(3);
		request_main_anim(1);
	}
	if (current_track && current_track->get_track_type() == 2)
		states[state_id]->think(this);
	camera_input_history->reset_history(false, true);
	update_camera_input();
	process_active_areas(2);
	set_transforms_dirty();
}

int actor_player_e::consume_ammo(int kind, int amount)
{
	if (unlimited_ammo)
		return amount;
	if (live_stats) {
		short *ammo = &live_stats->ammo[kind];
		if (ammo && *ammo >= amount) {
			*ammo = __max(0, *ammo - amount);
			return amount;
		}
	}
	return 0;
}

int actor_player_e::get_ammo_count(int kind)
{
	if (unlimited_ammo)
		return 9999;
	if (live_stats) {
		short *ammo = &live_stats->ammo[kind];
		if (ammo)
			return *ammo;
	}
	return 0;
}

void actor_player_e::check_ground()
{
	bool was_on_ground = on_ground;
	actor_game_fielder_e::check_ground();
	if (!was_on_ground && on_ground) {
		play_foot_contact(true, 0);
	}
}

void actor_player_e::update_powers()
{
	double dt = server->loc_tdelta;
	if (!live_stats)
		return;
	for (int i = 0; i < 10; i++) {
		double used = states[state_id]->power_rate(this, i) * dt;
		if (is_suspended || !wm_get_object(0) || (wm_get_object(0) && wm_get_object(0)->server != server))
			used = 0.0;
		switch (i) {
		case 0:
			live_stats->power[0] = __max(0.0, live_stats->power[0] - used);
			if (state_id == 12) {
				if (live_stats->power[0] <= 0.0f)
					set_state(3);
			} else if (live_stats->power[0] > 0.0f && state_id != 4 && state_id != 5 && state_id != 7 && state_id != 11 && state_id != 13 && state_id != 0) {
				set_state(12);
			}
			break;
		case 1:
		case 2:
			live_stats->power[i] = __max(0.0, live_stats->power[i] - used);
			break;
		}
	}
	int skin;
	if (model_inst && game_module->state->has_mighty_duke > 0.0f)
		skin = live_stats->power[2] > 0.0f ? 3 : 2;
	else
		skin = live_stats->power[2] > 0.0f ? 1 : 0;
	if (skin != body_skin_index) {
		body_skin_index = skin;
		set_part_skin_by_name("duke_body", player_skins[skin]);
	}
}

void actor_player_e::update_camera_input()
{
	camera_input_history->update_camera_offset(this);
}

void actor_player_e::give_cheat(const char *what, const char *count)
{
	if (!live_stats)
		return;
	int amount = count ? v_atoi(count) : -1;
	if (!strcmp(what, "all")) {
		give_cheat("ammo", 0);
		give_cheat("health", 0);
		give_cheat("keys", 0);
		give_cheat("weap", 0);
		give_cheat("bomb", 0);
	} else if (!strcmp(what, "kill")) {
		if (amount < 1)
			amount = 1;
		live_stats->kills += amount;
		message("%d kills given. (cheater!)", amount);
	} else if (!strcmp(what, "secret")) {
		if (amount < 1)
			amount = 1;
		live_stats->secrets += amount;
		message("%d secrets given. (cheater!)", amount);
	} else if (!strcmp(what, "ammo")) {
		send_give_event(GIVE_AMMO, 0, 500, false, false);
		send_give_event(GIVE_AMMO, 1, 500, false, false);
		send_give_event(GIVE_AMMO, 2, 500, false, false);
		message("all ammo provided. (cheater!)");
	} else if (!strcmp(what, "forcefield")) {
		send_give_event(GIVE_FORCEFIELD, 0, 0, false, false);
		message("forcefield provided. (cheater!)");
	} else if (!strcmp(what, "health")) {
		if (amount < 1)
			amount = 100;
		send_give_event(GIVE_HEALTH, 0, amount, false, false);
		message("%d health provided. (cheater!)", amount);
	} else if (!strcmp(what, "berserk")) {
		send_give_event(GIVE_BERSERK, 0, 0, false, false);
		message("berserk provided. (cheater!)");
	} else if (!strcmp(what, "jetpack")) {
		send_give_event(GIVE_JETPACK, 0, 0, false, false);
		message("jetpack provided. (cheater!)");
	} else if (!strcmp(what, "keys")) {
		for (int i = 0; i < 3; i++)
			send_give_event(GIVE_KEY, i, 1, false, false);
		message("all keys provided. (cheater!)");
	} else if (!strcmp(what, "weap")) {
		if (amount >= 0 && amount < 10) {
			if (amount == 7 && game_module->state->x3000_unlocked <= 0.0f)
				return;
			send_give_event(GIVE_WEAPON, amount, 1, false, false);
			message("weapon %d provided. (cheater!)", amount);
		} else {
			for (int i = 0; i < 10; i++) {
				char number[12];
				sprintf(number, "%d", i);
				give_cheat("weap", number);
			}
		}
	} else if (!strcmp(what, "nuke")) {
		if (amount <= 0)
			amount = 10;
		send_give_event(GIVE_NUKE, 0, amount, false, false);
		message("%d nuke(s) provided. (cheater!)", amount);
	} else if (!strcmp(what, "bomb")) {
		if (amount <= 0)
			amount = 1;
		send_give_event(GIVE_BOMB, 0, amount, false, false);
		message("%d diffused bomb(s) provided. (cheater!)", amount);
	} else if (!strcmp(what, "power")) {
		send_give_event(GIVE_POWERUP, 0, 0, false, false);
		message("power up provided. (cheater!)");
	}
}

// Force of a push of the player.
float get_kick_damage()
{
	float force = push_force;
	if (game_module->state->has_mighty_boot > 0.0f)
		force = power_scale * push_force;
	if (game_module->state->stats.power[2] > 0.0f)
		force *= 10.0f;
	return force;
}

bool actor_player_e::is_kick_anim(int state)
{
	return state == 3 || state == 5 || state == 4;
}

bool actor_player_e::is_dead()
{
	if (live_stats->health > 0 && main_anim_state != 20 && main_anim_state != 21 && main_anim_state != 22 && draw_enabled)
		return false;
	return true;
}

void actor_player_e::decay_excess_health()
{
	int max_health = live_stats->max_health;
	if (is_suspended || !wm_get_object(0) || (wm_get_object(0) && wm_get_object(0)->server != server))
		return;
	if (live_stats->health > max_health) {
		live_stats->health_decay_accumulator += (float)server->loc_tdelta;
		float time = live_stats->health_decay_accumulator / decay_time;
		int count = 0;
		while (time > 1.0) {
			time -= 1.0;
			count++;
		}
		if (count > 0) {
			live_stats->health -= count;
			if (live_stats->health < max_health)
				live_stats->health = max_health;
			live_stats->health_decay_accumulator = time;
		}
	} else {
		live_stats->health_decay_accumulator = 0.0f;
	}
}

void actor_player_e::update_damage_effects()
{
	vptrlist_t::node_t *n = damage_effects->get_first();
	while (n) {
		vptrlist_t::node_t *node = n;
		n = n->next;
		damage_effect_t *effect = (damage_effect_t *)node->ptr;
		if (effect->is_playing()) {
			effect->update_effect(server);
		} else {
			delete effect;
			damage_effects->remove_pos(node);
		}
	}
}

void actor_player_e::update_zoom()
{
	if ((int)get_player_cvar(25) == 0)
		zoom_active = (input_bits & 0x100) != 0;
	else if ((input_bits & 0x100) && !(old_input_bits & 0x100))
		zoom_active = !zoom_active;
	if (!field_e31 && !zoom_active)
		camera_distance_scale = base_camera_scale;
	else
		camera_distance_scale = 0.5f;
}

void actor_player_e::cycle_weapon()
{
	int weapon = live_stats->weapon;
	int next = live_stats->weapon;
	bool found = false;
	int count = 8;
	if (game_module->state->x3000_unlocked != 0.0f)
		count = 9;
	if (!(server->flags & 8))
		return;
	int step = 0;
	if ((input_bits & 0x400) && !(old_input_bits & 0x400))
		step = -1;
	else if ((input_bits & 0x800) && !(old_input_bits & 0x800))
		step = 1;
	while (step != 0 && !found) {
		next += step;
		if (next > count - 1)
			next = 0;
		else if (next < 0)
			next = count - 1;
		if (live_stats->have_weapon[next] && live_stats->ammo[weapon_ammo[next]] >= weapon_shot_ammo[next])
			found = true;
		if (next == weapon)
			found = true;
	}
	if (next != weapon) {
		char command[64];
		sprintf(command, "weap %d", next);
		cmd_execute(command);
	}
}

void actor_player_e::release_edge_on_lift(vec3_t *force)
{
	if ((*force)[1] > 0.0f && state_id == 8)
		set_state(3);
}

void actor_player_e::record_kick_hit(int uid, float time, int kind)
{
	memcpy(&kick_hits[0], &kick_hits[1], 2 * sizeof(player_request_t));
	kick_hits[2].target_uid = uid;
	kick_hits[2].hit_time = time;
	kick_hits[2].field_8 = kind;
}

void actor_player_e::store_user_state(void *file)
{
	int version = 2;
	int count = 0;
	int weapon = -1;
	int track = -1;
	actor_game_fielder_e::store_user_state(file);
	if (held_weapon)
		weapon = held_weapon->weapon;
	if (current_track)
		track = current_track->uid;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &weapon, sizeof(weapon));
	vfs_write(file, &mass.r_position, sizeof(mass.r_position));
	vfs_write(file, &mass.c_rotation, sizeof(mass.c_rotation));
	vfs_write(file, &track, sizeof(track));
	vfs_write(file, &track_segment, sizeof(track_segment));
	vfs_write(file, &track_step, sizeof(track_step));
	vfs_write(file, kick_hits, sizeof(kick_hits));
	count = damage_effects->get_count();
	vfs_write(file, &count, sizeof(count));
	for (vptrlist_t::node_t *n = damage_effects->get_first(); n; n = n->next) {
		damage_effect_t *effect = (damage_effect_t *)n->ptr;
		vfs_write(file, &effect->type, sizeof(effect->type));
		vfs_write(file, &effect->time, sizeof(effect->time));
	}
	vfs_write(file, &state_id, sizeof(state_id));
	states[state_id]->store(this, file);
	vfs_write(file, &move_velocity, sizeof(move_velocity));
	vfs_write(file, &wanted_move_velocity, sizeof(wanted_move_velocity));
	vfs_write(file, &push_velocity, sizeof(push_velocity));
}

void actor_player_e::restore_user_state(void *file)
{
	int version, weapon, track, state, count;
	actor_game_fielder_e::restore_user_state(file);
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &weapon, sizeof(weapon));
	vfs_read(file, &mass.r_position, sizeof(mass.r_position));
	vfs_read(file, &mass.c_rotation, sizeof(mass.c_rotation));
	vfs_read(file, &track, sizeof(track));
	vfs_read(file, &track_segment, sizeof(track_segment));
	vfs_read(file, &track_step, sizeof(track_step));
	vfs_read(file, kick_hits, sizeof(kick_hits));
	vfs_read(file, &count, sizeof(count));
	while (count--) {
		int type;
		float time;
		damage_effect_t *effect = new damage_effect_t;
		vfs_read(file, &type, sizeof(type));
		vfs_read(file, &time, sizeof(time));
		effect->init_effect(this, type, time);
		damage_effects->append(effect);
	}
	vfs_read(file, &state, sizeof(state));
	states[state]->restore(this, file);
	if (state == 0)
		state = 3;
	set_transforms_dirty();
	if (weapon != -1)
		live_stats->weapon = weapon;
	request_weapon(weapon);
	spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 32, 1, track);
	entity_t *e = spawn_search_get();
	if (e)
		current_track = (game_track_base_e *)e;
	spawn_search_stop();
	if (track != -1 && !current_track) {
		track_segment = -3;
		track_step = -3;
	}
	set_state(state);
	if (version >= 2) {
		vfs_read(file, &move_velocity, sizeof(move_velocity));
		vfs_read(file, &wanted_move_velocity, sizeof(wanted_move_velocity));
		vfs_read(file, &push_velocity, sizeof(push_velocity));
	}
}

void actor_player_e::send_player_transform()
{
	if (!server->state) {
		net_send_u8(12, true);
		net_send(&mass.r_position, sizeof(mass.r_position), true);
		net_send(&mass.c_rotation, sizeof(mass.c_rotation), true);
	}
}

void actor_player_e::handle_net_message(unsigned char message)
{
	unsigned long id = 0;
	unsigned char type, reset, sub, show, sound;
	vec3_t pos, rot, angles, side, position, rotation;
	int b58, b5c;
	switch (message) {
	case 1:
		net_receive(&input_bits, sizeof(input_bits));
		break;
	case 12: {
		net_receive(&position, sizeof(position));
		net_receive(&rotation, sizeof(rotation));
		if (!(server->flags & 8)) {
			mass.r_position = position;
			mass.c_rotation = rotation;
			set_transforms_dirty();
		}
		break;
	}
	case 3: {
		short amount;
		net_receive(&type, 1);
		net_receive(&sub, 1);
		net_receive(&amount, 2);
		net_receive(&show, 1);
		net_receive(&sound, 1);
		apply_give_event(type, sub, amount, show != 0, sound != 0);
		break;
	}
	case 4: {
		int kind;
		float damage;
		vec3_t dir;
		net_receive(&kind, 4);
		net_receive(&damage, 4);
		net_receive(&dir, sizeof(dir));
		apply_damage(kind, damage, dir, 0, 0);
		break;
	}
	case 2: {
		net_receive_u32(&id);
		request_weapon(id);
		break;
	}
	case 5: {
		net_receive(&pos, sizeof(pos));
		net_receive(&rot, sizeof(rot));
		net_receive_u32(&id);
		spawn_search("s=%d?t=%d?u=%d", sid, 1, id);
		edge_object = (object_e *)spawn_search_get();
		mass.c_rotation = rot;
		spawn_search_stop();
		if (edge_object) {
			set_state(8);
			vec3_t target = pos + edge_object->get_world_pos();
			move_along_ground(target - get_world_pos());
		}
		break;
	}
	case 6:
	case 7:
		net_receive(&id, 4);
		spawn_search("s=%d?t=%d?u=%d", sid, 1, id);
		use_target = (object_e *)spawn_search_get();
		spawn_search_stop();
		set_state(11);
		break;
	case 8: {
		net_receive(&pos, sizeof(pos));
		net_receive_u32(&id);
		spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 0x200000, 1, id);
		monkey_bar = (monkey_bar_e *)spawn_search_get();
		spawn_search_stop();
		if (monkey_bar) {
			set_state(10);
			vec3_t target = pos + monkey_bar->get_world_pos();
			move_along_ground(target - get_world_pos());
		}
		break;
	}
	case 9: {
		net_receive(&pos, sizeof(pos));
		net_receive(&rot, sizeof(rot));
		net_receive(&angles, sizeof(angles));
		net_receive(&side, sizeof(side));
		net_receive(&b58, 4);
		net_receive(&b5c, 4);
		net_receive(&reset, 1);
		net_receive(&id, 4);
		spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 0x20, 1, id);
		current_track = (game_track_base_e *)spawn_search_get();
		spawn_search_stop();
		track_enabled = false;
		set_state(4);
		approach_point = pos;
		walk_goal = rot;
		pre_walk_rotation = side;
		mass.c_rotation = angles;
		track_segment = b58;
		track_step = b5c;
		if (reset && current_track)
			current_track->align_actor_to_track(this);
		break;
	}
	case 10: {
		net_receive(&pos, sizeof(pos));
		net_receive(&rot, sizeof(rot));
		net_receive(&angles, sizeof(angles));
		net_receive(&id, 4);
		if (get_world_velocity()[1] < 0.0f)
			play_event_sound(12, 1);
		spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 0x20, 0x40, id);
		target_ladder = (area_ladder_e *)spawn_search_get();
		spawn_search_stop();
		field_c04 = 0;
		walk_goal = pos;
		mass.c_rotation = rot;
		pre_walk_rotation = angles;
		set_state(5);
		break;
	}
	case 11:
		net_receive(&pos, sizeof(pos));
		net_receive(&rot, sizeof(rot));
		net_receive(&id, 4);
		spawn_search("s=%d?t=%d?g=%d?u=%d", sid, 0x20, 0x80, id);
		teleporter = (area_teleport_e *)spawn_search_get();
		spawn_search_stop();
		approach_point = pos;
		mass.c_rotation = rot;
		set_state(7);
		break;
	}
}

void actor_player_e::get_recoil_dir(vec3_t *out)
{
	vec3_t dir, result;
	get_firing_dir(&dir);
	if (rend_camera_matrix())
		rend_camera_matrix()->mult_vector(&result, dir);
	result[1] *= -1.0f;
	if (out)
		*out = result;
}

bool actor_player_e::can_save_player_state()
{
	for (int i = 0; calm_states[i] != -1; ) {
		if (state_id == calm_states[i++])
			return false;
	}
	return true;
}

void actor_player_e::stop_motion()
{
	actor_game_fielder_e::stop_motion();
	clear_movement(true);
	if (state_id == 15) {
		set_state(3);
	}
}

bool actor_player_e::detonate_pipebombs()
{
	vptrlist_t list;
	actor_proj_pbomb_e *first = 0;
	bool found = false;
	list.init_mm(16, &game_module->mm);
	spawn_search("s=%d?t=%d?Y=%d", sid, 1, 0x400);
	for (entity_t *e = spawn_search_get(); e; e = spawn_search_get()) {
		if (e->get_classname() == classname_actor_proj_pbomb)
			list.append(e);
	}
	spawn_search_stop();
	for (vptrlist_t::node_t *n = list.get_first(); n; n = n->next) {
		actor_proj_pbomb_e *bomb = (actor_proj_pbomb_e *)n->ptr;
		if (!first) {
			first = bomb;
			bomb->bomb_count++;
		} else {
			actor_proj_pbomb_e *group = first;
			bool merge = false;
			while (group) {
				if (group->get_world_pos().dist(bomb->get_world_pos()) < group->damage_radius + bomb->damage_radius && group->bomb_count < 3) {
					merge = true;
					break;
				}
				if (!group->next_bomb_group) {
					group->next_bomb_group = bomb;
					bomb->bomb_count++;
					break;
				}
				group = group->next_bomb_group;
			}
			if (merge) {
				group->bomb_count++;
				group->mass.r_position = (group->get_world_pos() + bomb->get_world_pos()) * 0.5f;
				group->damage_radius += bomb->damage_radius * 0.5f;
				group->damage += bomb->damage;
				srv_kill(bomb->server, bomb);
			}
		}
	}
	for (actor_proj_pbomb_e *group = first; group; group = group->next_bomb_group) {
		group->trigger_detonation();
		found = true;
		if (group->next_bomb_group == group)
			break;
	}
	list.remove_all();
	return found;
}

void actor_player_e::request_teleport(area_teleport_e *teleport)
{
	vec3_t own, target, dir;
	if (teleport->transported_actor || state_id == 7)
		return;
	own = vec3_t(mass.r_position[0], 0.0f, mass.r_position[2]);
	target = teleport->get_world_pos();
	if (current_track && track_enabled)
		current_track->project_point_to_track(&target);
	target[1] = 0.0f;
	dir = target - own;
	if (dir.length_squared() < 0.001)
		ypr_2_cartes(&dir, mass.c_rotation);
	dir.normalize();
	vec3_t rot;
	cartes_2_ypr(&rot, dir);
	if ((server->flags & 8) && !server->state) {
		net_send_u8(11, true);
		net_send(&target, sizeof(target), true);
		net_send(&rot, sizeof(rot), true);
		net_send_u32(teleport->uid, true);
	}
}

void actor_player_e::s_handler()
{
}
