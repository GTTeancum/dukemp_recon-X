// ui_button: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_BUTTON_E_H
#define GAME_UI_BUTTON_E_H
#include "game/gen/ui_view_e.h"
#include "p3/p3_pml.h"

class ui_view_e;
class ui_button_e : public ui_view_e {	// size 0x308
public:
	dstring_t n_pml;	// 0x1e4
	dstring_t s_pml;	// 0x1e8
	dstring_t s2_pml;	// 0x1ec
	dstring_t d_pml;	// 0x1f0
	dstring_t p_pml;	// 0x1f4
	dstring_t commands[16];	// 0x1f8
	char type[16];	// 0x238
	unsigned char n_pml_flags;	// 0x248
	unsigned char s_pml_flags;	// 0x249
	unsigned char s2_pml_flags;	// 0x24a
	unsigned char d_pml_flags;	// 0x24b
	unsigned char p_pml_flags;	// 0x24c
	int commands_count;	// 0x250
	bool pushed;	// 0x254
	int button_type;	// 0x258: 0 push, 1 check, 2 radio
	bool cached[5];	// 0x25c
	pml_buffer_t buffers[5];	// 0x264
	bool has_pml_bounds;	// 0x304
	ui_button_e();
	virtual ~ui_button_e();
	virtual evalue_def_t *get_evalue_root();
	virtual const char *get_classname();
	virtual void handler();
	virtual void init();
	virtual void draw_view();
	virtual bool run_view_command(const char *command);
	virtual void handle_ui_event(ui_event_t *event);
	virtual bool dispatch_view_message(ui_view_e *view, int message, void *data, void *extra);
	virtual void on_view_changed(int flags);
	virtual bool is_pushed();	// slot 84
	virtual bool set_pushed(bool on);	// slot 85
	virtual void press_button();	// slot 86
	virtual void set_button_command(int index, const char *command);	// slot 87
	static evalue_def_t evd_n_pml, evd_s_pml, evd_s2_pml, evd_d_pml, evd_p_pml, evd_commands, evd_type;
	static evalue_def_t *last_evalue_def() { return &evd_type; }
};

#endif
