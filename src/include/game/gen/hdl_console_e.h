// hdl_console: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_HDL_CONSOLE_E_H
#define GAME_HDL_CONSOLE_E_H
#include "game/gen/ui_handler_default_e.h"

class hdl_console_e : public ui_handler_default_e {	// size 0x1e0
public:
	float scroll_time;	// 0x1d4: names ours
	int scroll_lines;	// 0x1d8
	bool scrolling;	// 0x1dc
	hdl_console_e();
	virtual void handler();
	virtual bool handle_view_id_message(int id, int message, void *data, void *extra);
	virtual void on_window_attach();
	virtual void on_window_show();
	virtual void on_window_hide();
};

#endif
