// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_GAME_FIELDER_E_H
#define GAME_ACTOR_GAME_FIELDER_E_H
#include "game/gen/actor_mover_e.h"

class game_track_base_e;

class actor_game_fielder_e : public actor_mover_e {	// size 0xb7c
public:
	bool track_enabled;	// 0xb1c
	bool saved_track_enabled;	// 0xb1d
	game_track_base_e *current_track;	// 0xb20: track that the object follows
	game_track_base_e *previous_track;	// 0xb24: the track before
	game_track_base_e *camera_track;	// 0xb28: track that the camera comes from
	vec3_t camera_lead;	// 0xb2c
	vec3_t last_track_origin;	// 0xb38
	vec3_t last_track_rotation;	// 0xb44, a rotation
	float camera_distance_scale;	// 0xb50
	int field_b54;	// 0xb54
	int track_segment;	// 0xb58
	int track_step;	// 0xb5c
	float shadow_width;	// 0xb60
	float shadow_alpha;	// 0xb64
	entity_t *shadow_decal;	// 0xb68
	entity_t *ground_effect_decal;	// 0xb6c
	bool has_move_contact;	// 0xb70
	bool is_view_active;	// 0xb71, in view
	float last_visible_time;	// 0xb74, time of the last view
	float last_dust_check_time;	// 0xb78, when dust at the feet was last looked at
	actor_game_fielder_e();
	virtual ~actor_game_fielder_e();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void clip_delta(vec3_t *);
	virtual void touch(colldesc_t *);
	virtual void suspend_gameplay();
	virtual void resume_gameplay();
	virtual void get_camera_shot(camera_shot_t *shot);
	virtual void check_ground();
	virtual void stop_motion();	// slot 131
	virtual void select_track();	// slot 132
	virtual void align_to_track();	// slot 133
	virtual void teleport_to(const vec3_t &position, const vec3_t &rotation);	// slot 134
	virtual void get_firing_dir(vec3_t *dir);	// slot 135
	virtual void get_firing_origin(vec3_t *origin);	// slot 136
	virtual int consume_ammo(int a1, int a2) { return a2; }	// slot 137
	virtual int get_ammo_count(int a1) { return 0; }	// slot 138
	virtual const char *get_shadow_script() { return "scripts/particles/decal_shadow.sc"; }	// slot 139
	virtual void update_track();	// slot 140
	virtual void clear_shadow_decals();	// slot 141
	virtual void place_shadow_decals();	// slot 142
	void reset_track_state();	// 0x8d8c0
	void spawn_surface_dust(const vec3_t &pos, const vec3_t &dir, colldesc_t *desc);	// 0x8e900
};

#endif
