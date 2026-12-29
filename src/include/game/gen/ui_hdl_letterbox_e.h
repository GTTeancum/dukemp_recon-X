// ui_hdl_letterbox: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HDL_LETTERBOX_E_H
#define GAME_UI_HDL_LETTERBOX_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_letterbox_e : public ui_handler_default_e {	// size 0x1e0
public:
	int state;	// 0x1d4
	double start_time;	// 0x1d8
	ui_hdl_letterbox_e();
	virtual ~ui_hdl_letterbox_e();
	virtual void handler();
	void start_letterbox_open();	// 0xa2fa0: open
	void start_letterbox_close();	// 0xa2fc0: close
};

#endif
