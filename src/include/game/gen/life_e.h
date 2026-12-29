// life: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_LIFE_E_H
#define GAME_LIFE_E_H
#include "game/gen/powerup_e.h"

extern const char *classname_life;

class life_e : public powerup_e {	// size 0xd14
public:
	life_e();
	virtual ~life_e();
	virtual const char *get_classname() { return classname_life; }
	virtual const char *get_default_name() { return classname_life; }
	virtual void init();
	virtual const char *get_model_name() { return "life"; }
	virtual unsigned long get_edit_color() { return 0xff663333; }
	virtual int pick_up(actor_player_e *player);
};

#endif
