// breakable: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_BREAKABLE_E_H
#define GAME_BREAKABLE_E_H
#include "game/gen/map_object_e.h"

class breakable_e : public map_object_e {	// size 0xbe0
public:
	int health;	// 0xb08
	float remaining_health;	// 0xb0c
	pin_t break_;	// 0xb10
	pin_t broken;	// 0xb78
	breakable_e();
	virtual ~breakable_e();
	virtual const char *get_classname() { return "breakable"; }
	virtual const char *get_default_name() { return "breakable"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void net_recv_update(bool);
	virtual void damage(object_e *, float);
	virtual bool is_broken() { return broken.value; }	// slot 108
	virtual void add_health(float amount);	// slot 109
	virtual void reset_breakable();	// slot 110
	virtual void break_object();	// slot 111
	void calc_mesh_bounds();	// 0xf1400
	virtual evalue_def_t *get_evalue_root() { return &evd_health; }
	static evalue_def_t evd_health;
	static evalue_def_t *last_evalue_def() { return &evd_health; }
};

#endif
