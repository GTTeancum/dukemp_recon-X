// monst_securitymech2: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_SECURITYMECH2_E_H
#define GAME_MONST_SECURITYMECH2_E_H
#include "game/gen/monst_securitymech_e.h"

extern const char *classname_monst_securitymech2;

class monst_securitymech2_e : public monst_securitymech_e {	// size 0xf68
public:
	float burst_delay;	// 0xf60
	int shots;	// 0xf64
	virtual const char *get_classname() { return classname_monst_securitymech2; }
	virtual const char *get_default_name() { return classname_monst_securitymech2; }
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void launch_ranged_attack();
};

#endif
