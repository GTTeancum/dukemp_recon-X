// area_flashlight: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_AREA_FLASHLIGHT_E_H
#define GAME_AREA_FLASHLIGHT_E_H
#include "game/gen/area_player_e.h"

class actor_player_e;
extern const char *classname_area_flashlight;

class area_flashlight_e : public area_player_e {	// size 0xaf4
public:
	area_flashlight_e();
	virtual ~area_flashlight_e();
	virtual const char *get_classname() { return classname_area_flashlight; }
	virtual const char *get_default_name() { return classname_area_flashlight; }
	virtual void handle_actor(actor_player_e *player);
};

#endif
