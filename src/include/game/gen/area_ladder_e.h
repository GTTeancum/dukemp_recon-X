// area_ladder: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_AREA_LADDER_E_H
#define GAME_AREA_LADDER_E_H
#include "game/gen/area_active_e.h"

extern const char *classname_area_ladder;

class area_ladder_e : public area_active_e {	// size 0xb00
public:
	int type;	// 0xaf4
	int top_type;	// 0xaf8
	float last_climb_time;	// 0xafc
	area_ladder_e();
	virtual ~area_ladder_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_top_type; }
	virtual const char *get_classname() { return classname_area_ladder; }
	virtual void edit_init();
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	bool is_above_ladder_bottom(actor_player_e *player, bool *below_top);	// 0x9a360
	bool can_grab_ladder(actor_player_e *player, bool *a2);	// 0x9a460: a2 is not used
	virtual const char *get_default_name() { return classname_area_ladder; }
	static evalue_def_t evd_type, evd_top_type;
	static evalue_def_t *last_evalue_def() { return &evd_top_type; }
};

#endif
