// monst_ratoid2: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_RATOID2_E_H
#define GAME_MONST_RATOID2_E_H
#include "game/gen/monst_ratoid_e.h"

extern const char *classname_monst_ratoid2;

class monst_ratoid2_e : public monst_ratoid_e {	// size 0xee8
public:
	virtual const char *get_classname() { return classname_monst_ratoid2; }
	virtual const char *get_default_name() { return classname_monst_ratoid2; }
	virtual entity_t *spawn_grenade();
	virtual void precache_grenades();
};

#endif
