// area_cold: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_AREA_COLD_E_H
#define GAME_AREA_COLD_E_H
#include "game/game_types.h"
#include "game/gen/area_player_e.h"

class actor_player_e;
extern const char *classname_area_cold;

class area_cold_e : public area_player_e {	// size 0xc5c
public:
	sprite_t breath[8];	// 0xaf4
	c_item_t *breath_shader;	// 0xc54
	float breath_delay;	// 0xc58
	area_cold_e();
	virtual ~area_cold_e();
	virtual const char *get_classname() { return classname_area_cold; }
	virtual const char *get_default_name() { return classname_area_cold; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void handle_actor(actor_player_e *player);
};

#endif
