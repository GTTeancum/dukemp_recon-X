// ui_group: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_GROUP_E_H
#define GAME_UI_GROUP_E_H
#include "game/gen/ui_view_e.h"

class ui_group_e : public ui_view_e {	// size 0x1e8
public:
	bool clip;	// 0x1e4
	ui_group_e();
	ui_view_e *get_prev_child(ui_view_e *child);	// 0x114210, name ours
	ui_view_e *get_next_child(ui_view_e *child);	// 0x114230, name ours
	ui_view_e *get_last_child();	// 0x114250, name ours
	ui_view_e *get_first_child();	// 0x114270, name ours
	virtual evalue_def_t *get_evalue_root();
	virtual const char *get_classname();
	virtual void handler();
	virtual void draw_view();
	virtual bool run_view_command(const char *command);
	virtual ui_view_e *find_view_by_id(int view_id);
	virtual ui_view_e *find_view_by_name(const char *view_name);
	virtual void handle_ui_event(ui_event_t *event);
	virtual void on_view_changed(int what);
	virtual void insert(ui_view_e *view, ui_view_e *before);	// slot 84
	virtual void remove(ui_view_e *view);	// slot 85
	virtual bool move(ui_view_e *view, bool back);	// slot 86
	virtual bool vf_87(int a1);	// slot 87
	static evalue_def_t evd_clip;
	static evalue_def_t *last_evalue_def() { return &evd_clip; }
};

#endif
