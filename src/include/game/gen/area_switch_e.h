// area_switch: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_AREA_SWITCH_E_H
#define GAME_AREA_SWITCH_E_H
#include "game/gen/area_player_e.h"

class actor_player_e;
extern const char *classname_area_switch;

class area_switch_e : public area_player_e {	// size 0xc9c
public:
	bool is_on;	// 0xaf4
	char sound_on[64];	// 0xaf5
	char sound_off[64];	// 0xb35
	int sound_type;	// 0xb78
	int switch_type;	// 0xb7c
	int animation_type;	// 0xb80
	int trigger_type;	// 0xb84
	bool start_on;	// 0xb88
	bool hint_arrow;	// 0xb89
	int on_value;	// 0xb8c
	int off_value;	// 0xb90
	pin_t signal;	// 0xb94
	pin_t on_exit;	// 0xbfc
	int button_pressed;	// 0xc64
	int button_held;	// 0xc68
	snd_element_t *on_sound;	// 0xc6c
	snd_element_t *off_sound;	// 0xc70
	vptrlist_t users;	// 0xc74: entities inside, name ours
	bmem_manager mm;	// 0xc88: nodes of the list
	area_switch_e();
	virtual ~area_switch_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_trigger_type; }
	virtual const char *get_classname() { return classname_area_switch; }
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual const char *get_default_name() { return classname_area_switch; }
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void net_recv_update(bool);
	virtual void handle_actor(actor_player_e *player);
	virtual void set_button_pressed(int a1);	// slot 113
	virtual void set_button_held(int a1);	// slot 114
	virtual bool can_press();	// slot 115
	virtual void play_switch_sound(snd_element_t *sound);	// slot 116
	static evalue_def_t evd_switch_type, evd_on_value, evd_off_value, evd_start_on, evd_hint_arrow, evd_sound_on, evd_sound_off, evd_sound_type, evd_animation_type, evd_trigger_type;
	static evalue_def_t *last_evalue_def() { return &evd_trigger_type; }
};

#endif
