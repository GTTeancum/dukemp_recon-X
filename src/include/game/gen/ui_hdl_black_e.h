// ui_hdl_black: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HDL_BLACK_E_H
#define GAME_UI_HDL_BLACK_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_black_e : public ui_handler_default_e {	// size 0x1e0
public:
	float black_fade;	// 0x1d4: how black the screen is
	float previous_black_fade;	// 0x1d8: value of the frame before
	float sampled_black_fade;	// 0x1dc
	ui_hdl_black_e();
	virtual ~ui_hdl_black_e();
	virtual void handler();
	virtual void on_window_show();
	void set_black_fade(float amount, bool show2, bool show3);	// 0x9eae0
	float get_black_fade();	// 0x9ed30
};

#endif
