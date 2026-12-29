// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_CAMERA_SHAKE_E_H
#define GAME_CAMERA_SHAKE_E_H
#include "game/game.h"

class camera_shake_e : public entity_t {	// size 0x168
public:
	bool start_active;	// 0xe4
	pin_t active;	// 0xe8
	vec3_t shake_offset;	// 0x150, of the camera
	vec3_t shake_rotation;	// 0x15c
	camera_shake_e();
	virtual ~camera_shake_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_active; }
	virtual void init();
	virtual void start_shake();	// slot 64
	virtual void stop_shake();	// slot 65
	static evalue_def_t evd_start_active;
	static evalue_def_t *last_evalue_def() { return &evd_start_active; }
};

#endif
