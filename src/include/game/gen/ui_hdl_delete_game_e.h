// ui_hdl_delete_game: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HDL_DELETE_GAME_E_H
#define GAME_UI_HDL_DELETE_GAME_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_delete_game_e : public ui_handler_default_e {	// size 0x1d4
public:
	ui_hdl_delete_game_e();
	virtual ~ui_hdl_delete_game_e();
	virtual bool handle_view_id_message(int id, int message, void *data, void *extra);
	virtual bool handle_view_message(ui_view_e *view, int message, void *data, void *extra);
	virtual void on_window_show();
	virtual void on_window_hide();
	virtual bool use_horizontal_tab_keys();
	void confirm_delete();	// 0x9f940
	void close_delete_prompt();	// 0x9f9d0
};

#endif
