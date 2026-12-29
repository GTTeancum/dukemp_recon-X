// ui_hdl_episode: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HDL_EPISODE_E_H
#define GAME_UI_HDL_EPISODE_E_H
#include "game/gen/ui_handler_default_e.h"
#include "game/game_state.h"

enum {	// state of a part of an episode, names ours
	EPS_LOCKED,
	EPS_CLOSED,
	EPS_OPEN,
	EPS_FINISHED
};

class ui_hdl_episode_e : public ui_handler_default_e {	// size 0x2aa64
public:
	int field_1d4;	// 0x1d4
	int field_1d8;	// 0x1d8
	int part_count;	// 0x1dc: parts of all episodes
	int choice;	// 0x1e0: identifier of the chosen part, the first one has 10
	bool part_row_overflows;	// 0x1e4
	game_state_t state;	// 0x1e8
	ui_hdl_episode_e();
	virtual ~ui_hdl_episode_e();
	virtual void handler();
	virtual bool handle_view_id_message(int id, int message, void *data, void *extra);
	virtual void on_window_show();
	virtual void on_window_hide();
	virtual bool use_horizontal_tab_keys();
	void update_difficulty_buttons();	// 0x9fc30: buttons of the skills
	void update_part_buttons();	// 0x9fd20: buttons of the parts
	void choose_part(int id);	// 0xa01f0: choose a part
	void get_chosen_part(int *episode, int *part);	// 0xa04c0: the choice
	int get_part_status(int episode, int part);	// 0xa0540: EPS_..., of the choice when negative
	void update_chosen_part();	// 0xa0660: texts for the choice
};

#endif
