// actor_camera: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_CAMERA_E_H
#define GAME_ACTOR_CAMERA_E_H
#include "game/gen/actor_base_e.h"

extern const char *classname_actor_camera;

// Moves the camera for a while; name ours.
struct camera_shot_t {	// size 0x60
	vec3_t position;	// 0x0
	vec3_t rotation;	// 0xc: the point it looks at
	float horizontal_slack;	// 0x18
	float vertical_slack;	// 0x1c
	bool blend_previous_shot;	// 0x20
	bool snap_to_shot;	// 0x21
	float duration;	// 0x24
	bool skip_camera_collision;	// 0x28
	vec3_t velocity;	// 0x2c
	vec3_t rotation_velocity;	// 0x38
	vec3_t impulse;	// 0x44
	vec3_t rotation_impulse;	// 0x50
	float start;	// 0x5c
	camera_shot_t &operator=(const camera_shot_t &a) { memcpy(this, &a, sizeof(*this)); return *this; }	// existence inferred: 0x8c920
	void clear() { memset(this, 0, sizeof(*this)); skip_camera_collision = true; }	// existence and name inferred: 0x8c2f0
};

class actor_camera_e : public actor_base_e {	// size 0xb94
public:
	camera_shot_t current_shot;	// 0xa64
	camera_shot_t previous_shot;	// 0xac4
	float field_b24;	// 0xb24
	int field_b28;	// 0xb28
	bool shaders_warmed_up;	// 0xb2c
	unsigned int tracking_frames;	// 0xb30, frames since the start, at most 4
	actor_base_e *tracked_actor;	// 0xb34, the object that it films
	actor_base_e *previous_target;	// 0xb38, the same in the last frame
	vptrlist_t transition_shots;	// 0xb3c, of camera_shot_t
	bmem_manager transition_node_pool;	// 0xb50
	vec3_t field_b64;	// 0xb64
	vec3_t field_b70;	// 0xb70
	vec3_t field_b7c;	// 0xb7c
	vec3_t field_b88;	// 0xb88
	actor_camera_e();
	virtual ~actor_camera_e();
	virtual const char *get_classname() { return classname_actor_camera; }
	virtual const char *get_default_name() { return classname_actor_camera; }
	virtual void c_handler();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void process_input(int);
	virtual void build_camera_matrices(matrix_t *, matrix_t *);
	virtual void suspend_gameplay();
	virtual void resume_gameplay();
	virtual void move_to_server(entity_proc_t *new_server);
	virtual void blend_camera_transitions();	// slot 107
	virtual void update_camera_position();	// slot 108
	virtual void update_camera_rotation();	// slot 109
	virtual void refresh_camera_cvars();	// slot 110
	void reset_camera_state();	// 0x8c2f0
	void queue_camera_transition(camera_shot_t *new_shot);	// 0x8cbb0
	void restart_tracking(actor_base_e *target);	// 0x8cc80
	actor_base_e *set_camera_target(actor_base_e *target);	// 0x8d590
	void clear_camera_target(actor_base_e *target);	// 0x8d5c0
};

#endif
