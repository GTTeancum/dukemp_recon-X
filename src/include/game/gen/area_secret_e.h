// area_secret: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_AREA_SECRET_E_H
#define GAME_AREA_SECRET_E_H
#include "game/gen/help_area_e.h"

class actor_player_e;
extern const char *classname_area_secret;

class area_secret_e : public help_area_e {	// size 0x1078
public:
	pin_t output;	// 0x100c
	snd_element_t *secret_sound;	// 0x1074
	area_secret_e();
	virtual ~area_secret_e();
	virtual const char *get_classname() { return classname_area_secret; }
	virtual const char *get_default_name() { return classname_area_secret; }
	virtual void init();
	virtual void destroy();
	virtual void handle_actor(actor_player_e *player);
};

#endif
