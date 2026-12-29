// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MAP_OBJECT_E_H
#define GAME_MAP_OBJECT_E_H
#include "game/gen/map_e.h"

class map_object_e : public map_e {	// size 0xb08
public:
	bool outside_lit;	// 0xb04
	map_object_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	virtual void pre_init();
	static evalue_def_t evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
