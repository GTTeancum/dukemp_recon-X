// monst_hovermech1: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_HOVERMECH1_E_H
#define GAME_MONST_HOVERMECH1_E_H
#include "game/gen/monst_hovermech_e.h"

extern const char *classname_monst_hovermech1;

class monst_hovermech1_e : public monst_hovermech_e {	// size 0xf54
public:
	virtual const char *get_classname() { return classname_monst_hovermech1; }
	virtual const char *get_default_name() { return classname_monst_hovermech1; }
	virtual void init();
	virtual void touch(colldesc_t *);
	virtual bool can_react_to_player_contact() { return false; }
	virtual bool is_player_above();
	virtual bool is_player_below();
	virtual void launch_ranged_attack();
};

#endif
