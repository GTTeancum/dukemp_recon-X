// monst_securitymech3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_SECURITYMECH3_E_H
#define GAME_MONST_SECURITYMECH3_E_H
#include "game/gen/monst_securitymech_e.h"

extern const char *classname_monst_securitymech3;

class monst_securitymech3_e : public monst_securitymech_e {	// size 0xf68
public:
	float gun_rate;	// 0xf60
	float rocket_rate;	// 0xf64
	virtual const char *get_classname() { return classname_monst_securitymech3; }
	virtual const char *get_default_name() { return classname_monst_securitymech3; }
	virtual void init();
	virtual void launch_ranged_attack();
};

#endif
