// stairs: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_STAIRS_E_H
#define GAME_STAIRS_E_H
#include "game/gen/map_object_e.h"

extern const char *classname_stairs;

class stairs_e : public map_object_e {	// size 0xb08
public:
	stairs_e();
	virtual ~stairs_e();
	virtual const char *get_classname() { return classname_stairs; }
	virtual const char *get_default_name() { return classname_stairs; }
	virtual void init();
	void calc_mesh_bounds();	// 0xc2c40
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	static evalue_def_t evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
