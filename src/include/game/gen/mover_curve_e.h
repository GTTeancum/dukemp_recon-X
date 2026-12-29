// mover_curve: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MOVER_CURVE_E_H
#define GAME_MOVER_CURVE_E_H
#include "game/gen/map_object_e.h"

class mover_curve_e : public map_object_e {	// size 0xd0c
public:
	vec3_t *way_point;	// 0xb08
	vec3_t *way_rot;	// 0xb0c
	vec3_t *way_curve;	// 0xb10
	float *way_factor;	// 0xb14
	unsigned int way_point_count;	// 0xb18
	int way_rot_count;	// 0xb1c
	int way_curve_count;	// 0xb20
	int way_factor_count;	// 0xb24
	bool start_running;	// 0xb28
	bool stop_at_point;	// 0xb29
	float speed;	// 0xb2c
	int loop_type;	// 0xb30
	pin_t active;	// 0xb34
	pin_t point_signal;	// 0xb9c
	pin_t pos_signal;	// 0xc04
	pin_t running;	// 0xc6c
	float *segment_lengths;	// 0xcd4, length of the curve from every point
	int from_point;	// 0xcd8
	int to_point;	// 0xcdc
	bool is_forward;	// 0xce0
	float remaining_distance;	// 0xce4
	float segment_length;	// 0xce8, length of the segment
	quat_t rot_from;	// 0xcec
	quat_t rot_to;	// 0xcfc
	mover_curve_e();
	virtual ~mover_curve_e();
	virtual const char *get_classname() { return "mover_curve"; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual unsigned int edit_camera_ctrl();
	virtual bool edit_get_camera(vec3_t *, vec3_t *, float *, float);
	virtual const char *get_default_name() { return "mover_curve"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void clip_delta(vec3_t *);
	virtual void update_local_transforms();
	void measure_segments();	// 0xfd0f0
	void wrap_point(int &index);
	void advance_segment();	// 0xfd330
	void step_along_path();	// 0xfd4e0
	virtual evalue_def_t *get_evalue_root() { return &evd_way_path; }
	static evalue_def_t evd_start_running, evd_stop_at_point, evd_speed, evd_loop_type, evd_way_point, evd_way_rot, evd_way_curve, evd_way_factor, evd_way_path;
	static evalue_def_t *last_evalue_def() { return &evd_way_path; }
};

#endif
