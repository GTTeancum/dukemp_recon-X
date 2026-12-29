// ui_handler_default: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HANDLER_DEFAULT_E_H
#define GAME_UI_HANDLER_DEFAULT_E_H
#include "game/gen/ui_handler_e.h"

extern const char *classname_ui_handler_default;

class ui_view_e;
class ui_handler_default_e : public ui_handler_e {	// size 0x1d4
public:
	char unk_e8[4];
	snd_element_t *refuse_sound;	// 0xec
	snd_element_t *accept_sound;	// 0xf0
	snd_element_t *click_sound;	// 0xf4
	snd_element_t *mouseover_sound;	// 0xf8
	unsigned int silent_click_count;	// 0xfc
	unsigned int accept_sound_count;	// 0x100
	unsigned int refuse_sound_count;	// 0x104
	int silent_click_ids[16];	// 0x108: views without a click sound
	int accept_sound_ids[16];	// 0x148: views with an accept sound
	int refuse_sound_ids[16];	// 0x188: views with a refusal sound
	int tooltip_view;	// 0x1c8: name ours
	float tooltip_time;	// 0x1cc: name ours
	float clock;	// 0x1d0: name ours
	ui_handler_default_e();
	virtual const char *get_classname() { return classname_ui_handler_default; }
	virtual void handler();
	virtual bool handle_view_id_message(int id, int message, void *data, void *extra);
	virtual bool handle_view_message(ui_view_e *view, int message, void *data, void *extra);
	virtual void on_window_attach();
	virtual void on_window_detach();
	virtual void on_window_show();
	virtual void on_window_hide();
	virtual bool use_horizontal_tab_keys() { return false; }	// slot 75
};

#endif
