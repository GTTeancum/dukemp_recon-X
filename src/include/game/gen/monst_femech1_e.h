// monst_femech1: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_FEMECH1_E_H
#define GAME_MONST_FEMECH1_E_H
#include "game/gen/monst_femech_e.h"

extern const char *classname_monst_femech1;

class monst_femech1_e : public monst_femech_e {	// size 0x1d40
public:
	virtual const char *get_classname() { return classname_monst_femech1; }
	virtual const char *get_default_name() { return classname_monst_femech1; }
	virtual void init();
};

#endif
