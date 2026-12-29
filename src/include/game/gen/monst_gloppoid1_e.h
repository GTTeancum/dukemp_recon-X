// monst_gloppoid1: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_GLOPPOID1_E_H
#define GAME_MONST_GLOPPOID1_E_H
#include "game/gen/monst_gloppoid_e.h"

extern const char *classname_monst_gloppoid1;

class monst_gloppoid1_e : public monst_gloppoid_e {	// size 0xf14
public:
	virtual const char *get_classname() { return classname_monst_gloppoid1; }
	virtual const char *get_default_name() { return classname_monst_gloppoid1; }
};

#endif
