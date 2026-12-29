// force_field: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_FORCE_FIELD_E_H
#define GAME_FORCE_FIELD_E_H
#include "game/gen/map_object_e.h"

extern const char *classname_force_field;

class force_field_e : public map_object_e {	// size 0xcc4
public:
	pin_t active;	// 0xb08
	bool start_active;	// 0xb70
	bool visible_;	// 0xb71
	bool projection;	// 0xb72
	bool generator;	// 0xb73
	vec3_t vertices[12];	// 0xb74, one triangle for every edge
	vec2_t texcoords[12];	// 0xc04
	unsigned long colors[12];	// 0xc64
	c_item_t *projection_shader;	// 0xc94
	c_item_t *flare_shader;	// 0xc98
	c_item_t *generator_model;	// 0xc9c
	vec3_t direction;	// 0xca0
	vec3_t center;	// 0xcac
	int emitter_part;	// 0xcb8
	int keycard_part;	// 0xcbc
	int key_type;	// 0xcc0
	force_field_e();
	virtual ~force_field_e();
	virtual const char *get_classname() { return classname_force_field; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_draw_3d(edit_draw_state_t, const vec3_t &, const vec3_t &);
	virtual void edit_destroy();
	virtual const char *get_default_name() { return classname_force_field; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void damage(object_e *, float);
	void load_generator();	// 0xbd0c0
	void free_generator();	// 0xbd290
	void disable_field();	// 0xbd2b0
	void enable_field();	// 0xbd2e0
	virtual evalue_def_t *get_evalue_root() { return &evd_generator; }
	static evalue_def_t evd_rotation, evd_key_type, evd_start_active, evd_visible, evd_projection, evd_generator;
	static evalue_def_t *last_evalue_def() { return &evd_generator; }
};

#endif
