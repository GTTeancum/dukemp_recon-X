// monst_rat: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_RAT_E_H
#define GAME_MONST_RAT_E_H
#include "game/gen/monst_shrunk_e.h"

extern const char *classname_monst_rat;

class monst_rat_e : public monst_shrunk_e {	// size 0xef0
public:
	static monst_anim_set_t anims;	// 0x17f8c0
	monst_rat_e();
	virtual ~monst_rat_e();
	virtual const char *get_classname() { return classname_monst_rat; }
	virtual const char *get_default_name() { return classname_monst_rat; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void handle_death(bool gib, bool in_front, int chance, int type);
	virtual const char *get_anim_set_name() { return "rat_anims"; }
	virtual monst_anim_set_t *get_anim_set() { return &anims; }
};

#endif
