// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_GAME_TRACK_BASE_E_H
#define GAME_GAME_TRACK_BASE_E_H
#include "game/gen/area_active_e.h"

class actor_game_fielder_e;
struct camera_shot_t;

class game_track_base_e : public area_active_e {	// size 0xaf8
public:
	int camera_trans;	// 0xaf4
	game_track_base_e();
	virtual ~game_track_base_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_camera_trans; }
	virtual int get_track_type() = 0;	// slot 112
	virtual void constrain_track_move(actor_game_fielder_e *object, vec3_t *move) = 0;	// slot 113
	virtual bool get_track_angles(actor_game_fielder_e *object, vec3_t *angles) = 0;	// slot 114
	virtual int is_facing_track_forward(actor_game_fielder_e *object) = 0;	// slot 115
	virtual void align_actor_to_track(actor_game_fielder_e *object) = 0;	// slot 116
	virtual void get_actor_camera_offset(vec3_t *offset, actor_game_fielder_e *object) = 0;	// slot 117
	virtual void get_position_camera_offset(vec3_t *offset, const vec3_t &position) = 0;	// slot 118
	virtual void build_camera_shot(actor_game_fielder_e *object, camera_shot_t *shot) = 0;	// slot 119
	virtual void turn_along_move(actor_game_fielder_e *object, const vec3_t &position) = 0;	// slot 120
	virtual bool allows_camera_offset(actor_game_fielder_e *object) = 0;	// slot 121
	virtual bool can_enter_track(actor_game_fielder_e *object, float *a2, float *a3, bool *a4) = 0;	// slot 122
	virtual void project_point_to_track(vec3_t *position) = 0;	// slot 123
	static evalue_def_t evd_camera_trans;
	static evalue_def_t *last_evalue_def() { return &evd_camera_trans; }
};

#endif
