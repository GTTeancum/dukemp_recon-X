// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_AREA_MOVEMENT_E_H
#define GAME_AREA_MOVEMENT_E_H
#include "game/gen/area_active_e.h"

class actor_player_e;

class area_movement_e : public area_active_e {	// size 0xaf4
public:
	area_movement_e();
	virtual ~area_movement_e();
	virtual void handle_actor(actor_player_e *player);
};

#endif
