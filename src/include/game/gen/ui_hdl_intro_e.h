// ui_hdl_intro: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HDL_INTRO_E_H
#define GAME_UI_HDL_INTRO_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_intro_e : public ui_handler_default_e {	// size 0x11e0
public:
	dstring_t lines[32][32];	// 0x1d4: 32 pages of 32 lines, names ours
	int fade_in_phase;	// 0x11d4
	int page;	// 0x11d8
	float fade;	// 0x11dc
	ui_hdl_intro_e();
	virtual ~ui_hdl_intro_e();
	virtual void handler();
	virtual bool handle_view_message(ui_view_e *view, int message, void *data, void *extra);
	virtual void on_window_attach();
	virtual void on_window_detach();
	virtual void on_window_show();
	virtual void on_window_hide();
	void update_intro_fade();	// 0xa2c20
};

#endif
