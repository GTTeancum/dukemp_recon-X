// monst_gloppoid3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_GLOPPOID3_E_H
#define GAME_MONST_GLOPPOID3_E_H
#include "game/gen/monst_gloppoid_e.h"

extern const char *classname_monst_gloppoid3;

class monst_gloppoid3_e : public monst_gloppoid_e {	// size 0xf2c
public:
	bool cloaked;	// 0xf14
	bool cloak_shader;	// 0xf15
	bool fading_in;	// 0xf16
	float full_health;	// 0xf18
	float cloak_alpha;	// 0xf1c
	float cloak_time;	// 0xf20
	float uncloak_time;	// 0xf24
	float cloak_rate;	// 0xf28
	void update_cloak();	// 0x20940
	virtual const char *get_classname() { return classname_monst_gloppoid3; }
	virtual const char *get_default_name() { return classname_monst_gloppoid3; }
	virtual void c_handler();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void finish_restore();
};

#endif
