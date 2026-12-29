// ui_handler: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HANDLER_E_H
#define GAME_UI_HANDLER_E_H
#include "game/game.h"

class ui_view_e;
class ui_window_e;

class ui_handler_e : public entity_t {	// size 0xe8
public:
	ui_window_e *window;	// 0xe4: name ours
	ui_handler_e();
	void set_window(ui_window_e *new_window);	// 0x1166e0, name ours
	virtual const char *get_classname();
	virtual void handler();
	virtual void sig_system();
	virtual void init();
	virtual bool handle_view_id_message(int id, int message, void *data, void *extra);	// slot 64
	virtual bool handle_view_message(ui_view_e *view, int message, void *data, void *extra);	// slot 65
	virtual ui_view_e *choose_next_tab_view(ui_view_e *view) { return 0; }	// slot 66
	virtual ui_view_e *choose_prev_tab_view(ui_view_e *view) { return 0; }	// slot 67
	virtual void on_window_attach();	// slot 68
	virtual void on_window_detach();	// slot 69
	virtual void on_window_show();	// slot 70
	virtual void on_window_hide();	// slot 71
	virtual void before_window_draw();	// slot 72
	virtual void on_window_focus();	// slot 73
	virtual void on_window_unfocus();	// slot 74
};

#endif
