// monst_ratoid3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_RATOID3_E_H
#define GAME_MONST_RATOID3_E_H
#include "game/gen/monst_ratoid_e.h"

extern const char *classname_monst_ratoid3;

class monst_ratoid3_e : public monst_ratoid_e {	// size 0xef0
public:
	entity_t *field_ee8;	// 0xee8
	bool death_glopp_released;	// 0xeec
	monst_ratoid3_e();
	virtual const char *get_classname() { return classname_monst_ratoid3; }
	virtual const char *get_default_name() { return classname_monst_ratoid3; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void set_alpha(float alpha);
	virtual void gib_body(bool gib);
	virtual entity_t *spawn_grenade();
	virtual void precache_grenades();
	void release_death_glopp();	// 0x27d00
};

#endif
