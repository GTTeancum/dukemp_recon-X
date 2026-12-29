// monst_roachoid2: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_ROACHOID2_E_H
#define GAME_MONST_ROACHOID2_E_H
#include "game/gen/monst_roachoid_e.h"

extern const char *classname_monst_roachoid2;

class monst_roachoid2_e : public monst_roachoid_e {	// size 0xeec
public:
	virtual const char *get_classname() { return classname_monst_roachoid2; }
	virtual const char *get_default_name() { return classname_monst_roachoid2; }
};

#endif
