// ui_hdl_credits: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HDL_CREDITS_E_H
#define GAME_UI_HDL_CREDITS_E_H
#include "game/gen/ui_handler_default_e.h"

class credits_e;
class ui_hdl_credits_e : public ui_handler_default_e {	// size 0x5f0
public:
	rect_t credits_start_rect;	// 0x1d4: place of the text at the start
	float time;	// 0x1e4: names ours
	int last_line;	// 0x1e8
	dstring_t lines[256];	// 0x1ec
	credits_e *credits;	// 0x5ec
	ui_hdl_credits_e();
	virtual ~ui_hdl_credits_e();
	virtual const char *get_classname() { return "ui_hdl_credits"; }
	virtual void handler();
	virtual bool handle_view_id_message(int id, int message, void *data, void *extra);
	virtual void on_window_attach();
	virtual void on_window_detach();
	virtual void on_window_show();
	virtual void on_window_hide();
	void position_credits();	// 0x9f680
	float get_credits_offset();	// 0x9f6f0
};

#endif
