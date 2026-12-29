// monst_pigoid2: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_PIGOID2_E_H
#define GAME_MONST_PIGOID2_E_H
#include "game/gen/monst_pigoid_e.h"

extern const char *classname_monst_pigoid2;

class monst_pigoid2_e : public monst_pigoid_e {	// size 0x135c
public:
	virtual const char *get_classname() { return classname_monst_pigoid2; }
	virtual const char *get_default_name() { return classname_monst_pigoid2; }
	virtual void init();
	virtual void launch_ranged_attack();
};

#endif
