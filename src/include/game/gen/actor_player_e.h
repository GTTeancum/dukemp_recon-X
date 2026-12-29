// actor_player: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_PLAYER_E_H
#define GAME_ACTOR_PLAYER_E_H
#include "game/gen/actor_game_fielder_e.h"

#include "game/player_states.h"
#include "game/player_stats.h"

class actor_weapon_e;
class actor_weap_base_e;
class actor_jetpack_e;
class area_ladder_e;
class area_teleport_e;
class boss_porkchopper_e;
class monkey_bar_e;
class input_history_t;
struct phys_constraint_t;
extern const char *classname_actor_player;

// What a kick has hit lately; three of them are kept, so that one kick hits a thing once. Name ours.
struct player_request_t {	// size 0xc
	int target_uid;	// 0x0
	float hit_time;	// 0x4: time
	int field_8;	// 0x8
};

// Arrow that points at an object; list actor_player_e::hint_arrows. Name ours.
class arrow_e;
struct hint_arrow_t {	// size 0x18
	entity_t *target;	// 0x0
	arrow_e *arrow;	// 0x4
	float alpha;	// 0x8
	bool visible;	// 0xc
	int track_end;	// 0x10
	entity_proc_t *server;	// 0x14
};

class actor_player_e : public actor_game_fielder_e {	// size 0x1120
public:
	int state_id;	// 0xb7c: current state
	player_state_t *states[18];	// 0xb80
	object_e *use_target;	// 0xbc8: switch or item, state 11
	area_ladder_e *target_ladder;	// 0xbcc: ladder, states 5 and 6
	monkey_bar_e *monkey_bar;	// 0xbd0: state 10
	object_e *edge_object;	// 0xbd4: object with the edge, states 8 and 9
	boss_porkchopper_e *porkchopper;	// 0xbd8: state 13
	area_teleport_e *teleporter;	// 0xbdc: state 7
	vec3_t approach_point;	// 0xbe0
	vec3_t walk_goal;	// 0xbec
	vec3_t pre_walk_rotation;	// 0xbf8
	int field_c04;	// 0xc04
	int body_skin_index;	// 0xc08: index of the skin of the body
	int wanted_main_anim_state;	// 0xc0c: animation state, requested
	int main_anim_state;	// 0xc10: current
	int old_main_anim_state;	// 0xc14: previous
	int wanted_additive_state;	// 0xc18: additive animation state, requested
	int additive_state;	// 0xc1c: current
	int old_additive_state;	// 0xc20: previous
	int wanted_pain_state;	// 0xc24: pain animation state, requested
	int pain_state;	// 0xc28: current
	int old_pain_state;	// 0xc2c: previous
	skmod_control_t fading_additive_anims[12];	// 0xc30
	skmod_control_t additive_anims[12];	// 0xc60
	float additive_fade_start;	// 0xc90
	skmod_control_t transition_anims[12];	// 0xc94
	const char *transition_anim_tags[12];	// 0xcc4: special word of each of transition_anims
	skmod_control_t fading_anims[12];	// 0xcf4
	skmod_control_t main_anims[12];	// 0xd24
	const char *main_anim_tags[12];	// 0xd54: special word of each of main_anims
	float anim_fade_start;	// 0xd84
	float main_anim_priority;	// 0xd88
	bool restart_anims;	// 0xd8c
	bool skip_anim_blend;	// 0xd8d
	bool played_bodyfall;	// 0xd8e
	skmod_control_t pain_anims[12];	// 0xd90
	player_request_t kick_hits[3];	// 0xdc0
	skmod_pose_t spine_pose;	// 0xde4: pose
	skmod_control_t spine_pose_anim;	// 0xde8: animation of the pose
	float spine_bend;	// 0xdec: bend of the spine
	actor_weap_base_e *held_weapon;	// 0xdf0: weapon in the hand
	actor_weap_base_e *pending_weapon;	// 0xdf4: weapon that comes next
	actor_jetpack_e *jetpack_actor;	// 0xdf8
	entity_t *flashlight;	// 0xdfc: flashlight
	unsigned int input_bits;	// 0xe00: input
	unsigned int old_input_bits;	// 0xe04: input of the frame before
	float pain_weight;	// 0xe08
	float respawn_countdown;	// 0xe0c: time until the restart after a death
	float jump_start_time;	// 0xe10
	float boost_block_time;	// 0xe14
	float last_land_time;	// 0xe18
	char unk_e1c[4];
	float steady_move_time;	// 0xe20
	float step_start_time;	// 0xe24
	float camera_tolerance_time;	// 0xe28
	int right_finger_bone;	// 0xe2c: bone of the right hand
	bool field_e30;	// 0xe30
	bool field_e31;	// 0xe31
	vec3_t wanted_move_velocity;	// 0xe34: wanted movement
	vec3_t move_velocity;	// 0xe40: current movement
	vec3_t push_velocity;	// 0xe4c: impulse
	int push_anim_request;	// 0xe58
	float push_end_time;	// 0xe5c
	vec3_t old_physics_velocity;	// 0xe60
	vec3_t jump_origin;	// 0xe6c: where the last jump began, or the edge he let go
	vec3_t jump_peak;	// 0xe78: only the height is used, the greatest one
	vec3_t fall_origin;	// 0xe84: position when the fall began
	vec3_t extra_rotation;	// 0xe90: additional rotation
	vec3_t old_world_position;	// 0xe9c: last position
	float last_edge_hang_time;	// 0xea8
	vptrlist_t *touched_movers;	// 0xeac: touched entities
	vptrlist_t *hint_arrows;	// 0xeb0: hint arrows
	vptrlist_t *damage_effects;	// 0xeb4: damage effects
	vptrlist_t *seen_monsters;	// 0xeb8
	bool restart_requested;	// 0xebc
	bool zoom_active;	// 0xebd
	bool use_requested;	// 0xebe
	bool wait_for_action_release;	// 0xebf
	bool field_ec0;	// 0xec0
	float popup_height_offset;	// 0xec4: height of the next popup text
	float footstep_clock;	// 0xec8
	int field_ecc;	// 0xecc
	bool spawn_fade_done;	// 0xed0
	float base_camera_scale;	// 0xed4
	bool unlimited_ammo;	// 0xed8: ammunition does not run out
	snd_element_t *event_sound_channels[2];	// 0xedc
	snd_element_t *voice_sound;	// 0xee4
	snd_element_t *weapon_change_sound;	// 0xee8
	snd_element_t *berserk_sound;	// 0xeec
	snd_element_t *pickup_sounds[32][4];	// 0xef0: sounds of the events
	dstring_t pending_voice;	// 0x10f0
	float voice_countdown;	// 0x10f4
	bool voice_is_path;	// 0x10f8
	bool force_pending_voice;	// 0x10f9
	bool in_funk_area;	// 0x10fa
	float uphill_anim_weight;	// 0x10fc
	float downhill_anim_weight;	// 0x1100
	float level_anim_weight;	// 0x1104
	float ground_pitch;	// 0x1108
	int auto_weapon_index;	// 0x110c: weapon to change to, -1: none
	float auto_switch_countdown;	// 0x1110
	phys_constraint_t *edge_constraint;	// 0x1114
	input_history_t *camera_input_history;	// 0x1118
	player_stats_t *live_stats;	// 0x111c
	actor_player_e();
	virtual ~actor_player_e();
	virtual const char *get_classname();
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void process_input(int);
	virtual void update_local_transforms();
	virtual void build_camera_matrices(matrix_t *, matrix_t *);
	virtual void touch(colldesc_t *);
	virtual void block(object_e *, object_e *);
	virtual void suspend_gameplay();
	virtual void resume_gameplay();
	virtual void move_to_server(entity_proc_t *new_server);
	virtual void get_camera_shot(camera_shot_t *shot);
	virtual vec3_t get_world_velocity();
	virtual void take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *get_damage_effect_script(float *a1);
	virtual void handle_net_message(unsigned char message);
	virtual void handle_ai_request(double time, unsigned char type);
	virtual void apply_acceleration(const vec3_t &acceleration);
	virtual void check_ground();
	virtual void stop_motion();
	virtual void teleport_to(const vec3_t &position, const vec3_t &rotation);
	virtual void get_firing_dir(vec3_t *dir);
	virtual void get_firing_origin(vec3_t *origin);
	virtual int consume_ammo(int kind, int amount);
	virtual int get_ammo_count(int kind);
	virtual const char *get_shadow_script();
	virtual void apply_damage(int type, float damage, const vec3_t &direction, entity_t *source, entity_t *owner);	// slot 143
	virtual void request_weapon(int weapon);	// slot 144
	virtual void set_checkpoint(const char *map, const char *name);	// slot 145
	virtual void turn_on_flashlight();	// slot 146
	virtual void turn_off_flashlight();	// slot 147
	virtual void give_cheat(const char *what, const char *count);	// slot 148
	void init_collision_rules();	// 0x77420
	void clear_expired_messages();	// 0x77550
	void load_player_dimensions();	// 0x77560
	float get_player_cvar(int index);	// 0x775b0
	void set_state(int new_state);	// 0x775d0
	void request_main_anim(int value);	// 0x77610
	void request_additive_anim(int state);	// 0x77620
	void request_pain_anim(int value);	// 0x776b0
	void set_edge_constraint(entity_t *entity);	// 0x776d0
	void clear_movement(bool stop_push);	// 0x77800
	void set_anim_visibility(bool on);	// 0x778c0
	void precache_gibs_and_sounds();	// 0x77a70
	bool is_event_sound_playing(int index);	// 0x77e30
	void play_event_sound(int event, int channel);	// 0x77e60
	void play_voice(const char *path, float delay, bool a3, bool a4);	// 0x77fb0
	void show_hint_arrow(entity_t *target);	// 0x78170
	void update_hint_arrows();	// 0x785f0
	void play_foot_contact(bool a1, colldesc_t *desc);	// 0x78aa0
	void send_give_event(int type, int sub, int amount, bool show, bool sound);	// 0x792f0
	void apply_give_event(int type, int sub, int amount, bool show, bool sound);	// 0x793a0
	void change_health(int amount, bool show);	// 0x79530
	void change_ammo(int amount, int sub, bool show);	// 0x796e0
	void give_weapon(int sub, bool show);	// 0x797b0
	void give_berserk(bool show);	// 0x799c0
	void raise_stat_limits(bool show);	// 0x79a10
	void count_defused_bombs(int amount, bool show);	// 0x79ad0
	void collect_nukes(int amount, bool show);	// 0x79b90
	void give_key(int sub, bool show);	// 0x79d10
	void give_forcefield(bool show);	// 0x79dd0
	void give_jetpack(bool show);	// 0x79e00
	void start_death_sequence(int type, const vec3_t *dir, float amount);	// 0x79e70
	void start_death(bool die);	// 0x7a2d0
	void request_restart(bool a1);	// 0x7a300
	void finish_weapon_change();	// 0x7a840
	void apply_push(vec3_t push, int speed);	// 0x7acb0
	void add_forcefield_hit(vec3_t point);	// 0x7adf0
	float get_damage_effect_time_left();	// 0x7b310
	bool has_burn_effect();	// 0x7b350
	void update_spawn_and_death_fades();	// 0x7b380
	void clear_touched_movers();	// 0x7b680
	void check_attached_touches();	// 0x7b690
	void scan_for_monsters();	// 0x7b730
	void show_popup_text(const char *text, unsigned long color, float duration);	// 0x7b9a0
	void update_popup_text();	// 0x7ba90
	int comment_on_monster(entity_t *monst, int kind);	// 0x7bbe0
	void queue_auto_weapon_switch(actor_weapon_e *gun);	// 0x7bdc0
	void update_animations();	// 0x7bea0
	void update_player_cvars();	// 0x7c9e0
	void update_move_velocity();	// 0x7ca70
	void update_spine_bend();	// 0x7c7f0
	void update_footsteps();	// 0x7cfb0
	void process_active_areas(int type_user_bits);	// 0x7d1e0
	void update_powers();	// 0x7d980
	void update_camera_input();	// 0x7db90
	bool is_kick_anim(int state);	// 0x7e030
	bool is_dead();	// 0x7e050
	void decay_excess_health();	// 0x7e090
	void update_damage_effects();	// 0x7e190
	void update_zoom();	// 0x7e200
	void cycle_weapon();	// 0x7e280
	void release_edge_on_lift(vec3_t *force);	// 0x7e370
	void record_kick_hit(int uid, float time, int kind);	// 0x7e3a0
	void send_player_transform();	// 0x7e7c0
	void get_recoil_dir(vec3_t *out);	// 0x7efc0
	bool can_save_player_state();	// 0x7f030
	bool detonate_pipebombs();	// 0x7f090
	void request_teleport(area_teleport_e *teleport);	// 0x7f2f0
};

#endif
