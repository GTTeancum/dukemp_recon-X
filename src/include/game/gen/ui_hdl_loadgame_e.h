// ui_hdl_loadgame: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HDL_LOADGAME_E_H
#define GAME_UI_HDL_LOADGAME_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class game_state_t;

class ui_hdl_loadgame_e : public ui_handler_default_e {	// size 0x1e0
public:
	int first;	// 0x1d4: saved game in the first of the four lines; names of the members are ours
	int count;	// 0x1d8
	game_state_t *games;	// 0x1dc
	ui_hdl_loadgame_e();
	virtual ~ui_hdl_loadgame_e();
	virtual void handler();
	virtual bool handle_view_id_message(int id, int message, void *data, void *extra);
	virtual bool handle_view_message(ui_view_e *view, int message, void *data, void *extra);
	virtual void on_window_detach();
	virtual void on_window_show();
	void refresh_load_menu();	// 0xa32f0
	void clear_saved_games();	// 0xa3640
	void read_games();	// 0xa33c0
	void update_games();	// 0xa3670
	void update_save_pictures(bool force);	// 0xa3ed0: pictures
	void get_awards_text(int index, char *str, int size);	// 0xa40d0
	void get_powers_text(int index, char *str, int size);	// 0xa4370
	void update_arrows();	// 0xa44c0
	void load_selected();	// 0xa45e0
	int get_selected();	// 0xa4630
};

#endif
