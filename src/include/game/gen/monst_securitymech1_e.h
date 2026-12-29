// monst_securitymech1: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_SECURITYMECH1_E_H
#define GAME_MONST_SECURITYMECH1_E_H
#include "game/gen/monst_securitymech_e.h"

extern const char *classname_monst_securitymech1;

class monst_securitymech1_e : public monst_securitymech_e {	// size 0xf60
public:
	virtual const char *get_classname() { return classname_monst_securitymech1; }
	virtual const char *get_default_name() { return classname_monst_securitymech1; }
	virtual void init();
};

#endif
