// monst_femech3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_FEMECH3_E_H
#define GAME_MONST_FEMECH3_E_H
#include "game/gen/monst_femech_e.h"

extern const char *classname_monst_femech3;

class monst_femech3_e : public monst_femech_e {	// size 0x1d40
public:
	virtual const char *get_classname() { return classname_monst_femech3; }
	virtual const char *get_default_name() { return classname_monst_femech3; }
	virtual void init();
	virtual void set_alpha(float alpha);
	virtual void on_anim_start(int anim);
};

#endif
