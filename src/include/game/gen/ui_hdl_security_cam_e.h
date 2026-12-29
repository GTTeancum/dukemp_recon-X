// ui_hdl_security_cam: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HDL_SECURITY_CAM_E_H
#define GAME_UI_HDL_SECURITY_CAM_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_security_cam_e : public ui_handler_default_e {	// size 0x214
public:
	int buttons[16];	// 0x1d4, name ours
	ui_hdl_security_cam_e();
	virtual ~ui_hdl_security_cam_e();
	virtual void handler();
	virtual bool handle_view_message(ui_view_e *view, int message, void *data, void *extra);
	virtual void on_window_attach();
	virtual void on_window_detach();
	virtual void on_window_show();
};

#endif
