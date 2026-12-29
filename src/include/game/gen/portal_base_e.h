// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_PORTAL_BASE_E_H
#define GAME_PORTAL_BASE_E_H
#include "game/game.h"

class portal_base_e : public entry_point_e {	// size 0xb04
public:
	entity_proc_t *world_server;	// 0xb00, world of its own
	portal_base_e();
	virtual ~portal_base_e();
	virtual evalue_def_t *get_evalue_root();
	virtual void pre_init();
	static evalue_def_t evd_position;
	static evalue_def_t *last_evalue_def() { return &evd_position; }
};

#endif
