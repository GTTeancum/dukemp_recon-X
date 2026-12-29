// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_AREA_PLAYER_E_H
#define GAME_AREA_PLAYER_E_H
#include "game/gen/area_active_e.h"

class actor_player_e;

class area_player_e : public area_active_e {	// size 0xaf4
public:
	area_player_e();
	virtual ~area_player_e();
	virtual void handle_actor(actor_player_e *player);
	virtual void load_player_dimensions();	// slot 112
};

#endif
