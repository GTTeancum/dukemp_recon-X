// ui_hdl_help: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HDL_HELP_E_H
#define GAME_UI_HDL_HELP_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_help_e : public ui_handler_default_e {	// size 0x4f8
public:
	dstring_t texts[200];	// 0x1d4: names ours
	int page;	// 0x4f4
	ui_hdl_help_e();
	virtual ~ui_hdl_help_e();
	virtual void handler();
	virtual bool handle_view_id_message(int id, int message, void *data, void *extra);
	virtual bool handle_view_message(ui_view_e *view, int message, void *data, void *extra);
	virtual void on_window_attach();
	virtual void on_window_show();
	void show_help_page(int a1);	// 0xa0c60
	const char *get_binding_name(const char *device, const char *impulse);	// 0xa0da0
	void turn_help_page(int step, bool sound);	// 0xa0eb0
};

#endif
