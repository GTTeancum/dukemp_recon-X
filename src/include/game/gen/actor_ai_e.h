// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_AI_E_H
#define GAME_ACTOR_AI_E_H
#include "game/gen/actor_base_e.h"

class actor_ai_e : public actor_base_e {	// size 0xa68
public:
	int can_be_seen;	// 0xa64
	actor_ai_e();
	virtual ~actor_ai_e();
	virtual void handle_ai_request(double time, unsigned char type) {}	// slot 107
	virtual void set_ai_request_limit(unsigned char type, unsigned int limit);	// slot 108
	virtual void schedule_ai_request(double time, unsigned char type);	// slot 109
	virtual void cancel_ai_requests();	// slot 110
};

#endif
