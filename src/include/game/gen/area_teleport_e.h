// area_teleport: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_AREA_TELEPORT_E_H
#define GAME_AREA_TELEPORT_E_H
#include "game/gen/area_waypoint_e.h"

class actor_player_e;
extern const char *classname_area_teleport;

class actor_teleffect_e;
class area_teleport_e : public area_waypoint_e {	// size 0xd74
public:
	pin_t teleport_on;	// 0xb5c
	pin_t force_trigger;	// 0xbc4
	pin_t on_depart;	// 0xc2c
	pin_t on_arrive;	// 0xc94
	char target[32];	// 0xcfc
	bool start_on;	// 0xd1c
	int effect_type;	// 0xd20
	int fade_style;	// 0xd24
	float delay;	// 0xd28
	area_teleport_e *destination_area;	// 0xd2c: the target
	actor_player_e *transported_actor;	// 0xd30: the actor on its way
	actor_teleffect_e *teleport_effect;	// 0xd34
	int fade_direction;	// 0xd38: 1 fade out, -1 fade in
	float fade_wait;	// 0xd3c: seconds to wait
	vptrlist_t users;	// 0xd40: entities inside, name ours
	bmem_manager mm;	// 0xd54: nodes of the list
	int transport_stage;	// 0xd68: step of the transport
	bool fade_enabled;	// 0xd6c: fade is on
	float fade_start_time;	// 0xd70: time of the last step
	area_teleport_e();
	virtual ~area_teleport_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_delay; }
	virtual const char *get_classname() { return classname_area_teleport; }
	virtual const char *get_default_name() { return classname_area_teleport; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void handle_actor(actor_player_e *player);
	void start_teleport(actor_player_e *player);	// 0x9d6e0: start the transport
	void move_to_destination();	// 0x9d890
	static evalue_def_t evd_rotation, evd_target, evd_start_on, evd_effect_type, evd_fade_style, evd_delay;
	static evalue_def_t *last_evalue_def() { return &evd_delay; }
};

#endif
