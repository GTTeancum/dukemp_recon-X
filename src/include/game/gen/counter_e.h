// counter: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_COUNTER_E_H
#define GAME_COUNTER_E_H
#include "game/game.h"

class counter_e : public logic_e {	// size 0x2ac
public:
	pin_t start;	// 0xe4
	pin_t stop;	// 0x14c
	pin_t reset;	// 0x1b4
	pin_t output;	// 0x21c
	bool repeat;	// 0x284
	bool bounce;	// 0x285
	int count_from;	// 0x288
	int count_to;	// 0x28c
	float frequency;	// 0x290
	bool start_active;	// 0x294
	int count_value;	// 0x298
	int restart_pending;	// 0x29c
	float count_elapsed;	// 0x2a0, time since the last count
	int is_counting;	// 0x2a4
	int is_counting_forward;	// 0x2a8
	counter_e();
	virtual ~counter_e();
	virtual evalue_def_t *get_evalue_root();
	virtual const char *get_classname();
	virtual const char *get_default_name() { return "counter"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_count_from, evd_count_to, evd_start_active, evd_frequency, evd_repeat, evd_bounce;
	static evalue_def_t *last_evalue_def() { return &evd_bounce; }
};

#endif
