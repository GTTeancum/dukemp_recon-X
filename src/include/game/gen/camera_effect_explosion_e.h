// camera_effect_explosion: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_CAMERA_EFFECT_EXPLOSION_E_H
#define GAME_CAMERA_EFFECT_EXPLOSION_E_H
#include "game/gen/camera_shake_e.h"

extern const char *classname_camera_effect_explosion;

class camera_effect_explosion_e : public camera_shake_e {	// size 0x188
public:
	float strength;	// 0x168
	float next_push;	// 0x16c
	int state;	// 0x170, 0: full strength, 1: fades out, 2: over
	float hold_time;	// 0x174
	float fade_time;	// 0x178
	float elapsed;	// 0x17c, in this state
	char unk_180[4];
	bool started;	// 0x184
	bool finished;	// 0x185
	camera_effect_explosion_e();
	virtual ~camera_effect_explosion_e();
	virtual const char *get_classname() { return classname_camera_effect_explosion; }
	virtual const char *get_default_name() { return classname_camera_effect_explosion; }
	virtual void handler();
	virtual void start_shake();
};

#endif
