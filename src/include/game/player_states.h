// State machine of the player: one object per state, held by actor_player_e::states. The first argument of every function is the player.
// The original names no class of it; the names here are ours, the numbers are those of actor_player_e::state_id.
#ifndef GAME_PLAYER_STATES_H
#define GAME_PLAYER_STATES_H
#include "game/game.h"

class actor_player_e;
class actor_jetpack_e;
class object_e;
class monkey_bar_e;
struct camera_shot_t;
struct anim_desc_t;

// Bits of actor_player_e::input_bits. Names ours.
enum player_input_t {
	PI_LEFT = 1, PI_RIGHT = 2, PI_JUMP = 4, PI_UP = 8, PI_DOWN = 0x10, PI_FIRE = 0x20, PI_KICK = 0x40, PI_FIRE2 = 0x80, PI_LOOK = 0x200
};

class player_state_t {	// size 0x4, vtable 0x136d00
public:
	virtual ~player_state_t() {}
	virtual void enter(actor_player_e *p, int previous) {}	// slot 1
	virtual void leave(actor_player_e *p, int next) {}	// slot 2
	virtual void think(actor_player_e *p) {}	// slot 3
	virtual void physics(actor_player_e *p) {}	// slot 4
	virtual void touch(actor_player_e *p, colldesc_t *desc) {}	// slot 5
	virtual void camera(actor_player_e *p, camera_shot_t *shot) {}	// slot 6
	virtual float power_rate(actor_player_e *p, int power) { return 1.0f; }	// slot 7
	virtual void store(actor_player_e *p, void *file) {}	// slot 8
	virtual void restore(actor_player_e *p, void *file) {}	// slot 9
	virtual void get_fire_dir(actor_player_e *p, vec3_t *dir);	// slot 10
	virtual void get_fire_origin(actor_player_e *p, vec3_t *pos);	// slot 11
	virtual bool start_anim(actor_player_e *p, anim_desc_t *anim, int slot);	// slot 12
	virtual bool start_transition(actor_player_e *p, anim_desc_t *anim, int slot);	// slot 13
	virtual bool start_additive(actor_player_e *p, anim_desc_t *anim, int slot);	// slot 14
	virtual bool start_pain(actor_player_e *p, anim_desc_t *anim, int slot);	// slot 15
	virtual void update_controls(actor_player_e *p) {}	// slot 16
	virtual void update_slope_anims(actor_player_e *p);	// slot 17
	vec3_t get_side_move_dir(actor_player_e *p, bool a2, vec3_t *view);	// 0x87fd0: direction that the input asks for
	bool try_jump(actor_player_e *p);	// 0x88210: jump
	float get_anim_time_left(c_item_t *model, skmod_control_t *anims);	// 0x89160: seconds left of the animations
	object_e *find_nearest_actor(actor_player_e *p, float range, int type_user);	// 0x89230
	bool has_step_clearance(actor_player_e *p);	// 0x89390
	bool can_grab_monkey_bar(actor_player_e *p, monkey_bar_e *bar, vec3_t *pos);	// 0x89510
	bool find_grabbable_edge(actor_player_e *p, vec3_t *pos, object_e **edge);	// 0x89a40
	bool has_room_to_stand(actor_player_e *p, unsigned int *type, unsigned int *type_user);	// 0x8a2b0: room to stand up
	bool has_room_ahead(actor_player_e *p);	// 0x8a390: nothing in front
	float approach_weight(actor_player_e *p, float value, float target, float rate);	// 0x89320: moves the value to the target
};

// State 0: no control.
class player_state_0_t : public player_state_t {	// size 0x4, vtable 0x136a60
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void update_controls(actor_player_e *p);
};

// State 1: look at the camera for five seconds.
class player_state_1_t : public player_state_0_t {	// size 0x8, vtable 0x136a18
public:
	float time;	// 0x4
	virtual void enter(actor_player_e *p, int previous);
	virtual void think(actor_player_e *p);
};

// State 2: caught by a gator.
class player_state_2_t : public player_state_0_t {	// size 0x4, vtable 0x1369d0
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
};

// State 3: on the ground and in the air.
class player_state_3_t : public player_state_t {	// size 0x10, vtable 0x136978
public:
	float idle_time;	// 0x4: seconds without input
	int talk_line;	// 0x8: position in the talk, -1: none
	int talk_order;	// 0xc: number of the talk
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void update_controls(actor_player_e *p);
	virtual void check_interactions(actor_player_e *p);	// slot 18
	virtual void update_jump_anim(actor_player_e *p);	// slot 19
	virtual void update_idle_anim(actor_player_e *p);	// slot 20
	bool can_show_use_hint(actor_player_e *p, entity_t *e);	// 0x86970
};

// State 4: walk onto another track.
class player_state_4_t : public player_state_t {	// size 0x4, vtable 0x136930
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void update_controls(actor_player_e *p);
};

// State 5: walk to a ladder.
class player_state_5_t : public player_state_t {	// size 0x4, vtable 0x1368e8
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void update_controls(actor_player_e *p);
};

// State 6: on a ladder.
class player_state_6_t : public player_state_t {	// size 0x8, vtable 0x1368a0
public:
	bool at_ladder_top;	// 0x4: at the top
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void get_fire_dir(actor_player_e *p, vec3_t *dir);
	virtual void get_fire_origin(actor_player_e *p, vec3_t *pos);
	virtual void update_controls(actor_player_e *p);
};

// State 7: teleport.
class player_state_7_t : public player_state_t {	// size 0x4, vtable 0x136858
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void update_controls(actor_player_e *p);
};

// State 8: hang on an edge.
class player_state_8_t : public player_state_t {	// size 0x8, vtable 0x136810
public:
	float time;	// 0x4
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void update_controls(actor_player_e *p);
	bool should_play_grab_relief(actor_player_e *p);	// 0x803a0
};

// State 9: climb onto an edge.
class player_state_9_t : public player_state_t {	// size 0x20, vtable 0x1367c8
public:
	int climb_phase;	// 0x4: 0 up, 1 forward
	vec3_t phase_offset;	// 0x8: movement so far
	vec3_t climb_start;	// 0x14: start
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void update_controls(actor_player_e *p);
};

// State 10: on monkey bars.
class player_state_10_t : public player_state_t {	// size 0x3c, vtable 0x136780
public:
	vec3_t bar_pos;	// 0x4
	float time;	// 0x10
	bool moving;	// 0x14
	float phase;	// 0x18
	vec3_t start;	// 0x1c
	vec3_t delta;	// 0x28
	float move_time;	// 0x34
	float fire_time;	// 0x38
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void update_controls(actor_player_e *p);
	float interpolate_segment(float t, const float *y, const float *x, int i);	// 0x85160
	int find_sample_segment(float t, const float *y, const float *x, int count);	// 0x85190
};

// State 11: use a switch or an item.
class player_state_11_t : public player_state_t {	// size 0x8, vtable 0x136738
public:
	bool activated_target;	// 0x4: used, waits for the end of the animation
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void update_controls(actor_player_e *p);
	bool uses_lever_anim(actor_player_e *p);	// 0x87b70: the switch is of animation type 1
};

// State 12: jetpack.
class player_state_12_t : public player_state_t {	// size 0x28, vtable 0x1366f0
public:
	actor_jetpack_e *jetpack;	// 0x4
	float next_burn_time;	// 0x8: time of the next burn
	vec3_t velocity;	// 0xc
	vec3_t bounce;	// 0x18
	float height2;	// 0x24: squared distance to the ground
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual float power_rate(actor_player_e *p, int power);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void update_controls(actor_player_e *p);
	float get_hover_lift(actor_player_e *p);	// 0x82340
};

// State 13: on the ropes of the pork chopper.
class player_state_13_t : public player_state_t {	// size 0x32c, vtable 0x1366a8
public:
	vec3_t points[32];	// 0x4: bones of the rope
	vec3_t old_points[32];	// 0x184
	int nearest[2];	// 0x304
	int old_nearest[2];	// 0x30c
	vec3_t dir1;	// 0x314: along the rope above the player
	vec3_t dir2;	// 0x320: along the rope at the player
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void camera(actor_player_e *p, camera_shot_t *shot);
	virtual void get_fire_dir(actor_player_e *p, vec3_t *dir);
	virtual void get_fire_origin(actor_player_e *p, vec3_t *pos);
	virtual void update_controls(actor_player_e *p);
	void sample_rope_bones(actor_player_e *p);	// 0x80bd0
	void follow_rope(actor_player_e *p);	// 0x81610
};

// State 14: kick.
class player_state_14_t : public player_state_t {	// size 0x10, vtable 0x136660
public:
	bool hit_checked;	// 0x4: hit
	bool wall_checked;	// 0x5
	bool kick_voice_played;	// 0x6: sound started
	float time;	// 0x8
	int target;	// 0xc
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void update_controls(actor_player_e *p);
	void resolve_kick_contact(actor_player_e *p, bool wall);	// 0x82b70
};

// State 15: sliding kick.
class player_state_15_t : public player_state_t {	// size 0xc, vtable 0x136618
public:
	float time;	// 0x4
	float end_time;	// 0x8
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void update_controls(actor_player_e *p);
};

// State 16: no gravity, moves along the axes.
class player_state_16_t : public player_state_t {	// size 0x4, vtable 0x1365d0
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void update_controls(actor_player_e *p);
};

// State 17: no gravity, moves with the view.
class player_state_17_t : public player_state_t {	// size 0x4, vtable 0x136588
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void update_controls(actor_player_e *p);
};

#endif
