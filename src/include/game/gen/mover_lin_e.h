// mover_lin: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MOVER_LIN_E_H
#define GAME_MOVER_LIN_E_H
#include "game/gen/map_object_e.h"

class mover_lin_e : public map_object_e {	// size 0xd04
public:
	vec3_t *way_point;	// 0xb08
	vec3_t *way_rot;	// 0xb0c
	unsigned int way_point_count;	// 0xb10
	int way_rot_count;	// 0xb14
	bool start_running;	// 0xb18
	bool stop_at_point;	// 0xb19
	float speed;	// 0xb1c
	int loop_type;	// 0xb20
	pin_t active;	// 0xb24
	pin_t point_signal;	// 0xb8c
	pin_t pos_signal;	// 0xbf4
	pin_t running;	// 0xc5c
	int from_point;	// 0xcc4
	int to_point;	// 0xcc8
	bool is_forward;	// 0xccc
	vec3_t dir;	// 0xcd0
	float remaining;	// 0xcdc
	float distance;	// 0xce0
	quat_t rot_from;	// 0xce4
	quat_t rot_to;	// 0xcf4
	void set_segment()
	{
		dir = way_point[to_point] - way_point[from_point];
		distance = remaining = dir.length();
		vec3_normalize_fast(&dir, dir);
		rot_from.set_ypr(way_rot[from_point]);
		rot_to.set_ypr(way_rot[to_point]);
	}
	mover_lin_e();
	virtual ~mover_lin_e();
	virtual const char *get_classname() { return "mover_lin"; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual unsigned int edit_camera_ctrl();
	virtual bool edit_get_camera(vec3_t *, vec3_t *, float *, float);
	virtual const char *get_default_name() { return "mover_lin"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void clip_delta(vec3_t *);
	virtual void update_local_transforms();
	void wrap_point(int &index);
	void advance_segment();	// 0xfbce0
	void step_along_path();	// 0xfbf00
	virtual evalue_def_t *get_evalue_root() { return &evd_way_path; }
	static evalue_def_t evd_start_running, evd_stop_at_point, evd_speed, evd_loop_type, evd_way_point, evd_way_rot, evd_way_path;
	static evalue_def_t *last_evalue_def() { return &evd_way_path; }
};

#endif
