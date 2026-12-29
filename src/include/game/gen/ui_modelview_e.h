// ui_modelview: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_MODELVIEW_E_H
#define GAME_UI_MODELVIEW_E_H
#include "game/gen/ui_view_e.h"

class ui_modelview_e : public ui_view_e {	// size 0x4b0
public:
	char model[64];	// 0x1e4
	char skins[10][64];	// 0x224
	int skins_count;	// 0x4a4
	c_item_t *model_instance;	// 0x4a8
	int skin_index;	// 0x4ac
	ui_modelview_e();
	virtual ~ui_modelview_e();
	virtual evalue_def_t *get_evalue_root();
	virtual const char *get_classname();
	virtual void handler();
	virtual void init();
	virtual void draw_view();
	virtual bool run_view_command(const char *command);
	virtual void play_animation(const char *anim_name);	// slot 84
	virtual void set_model(const char *name);	// slot 85
	virtual void set_skin(int index, const char *skin);	// slot 86
	virtual int change_skin(int skin);	// slot 87
	void release_model();	// 0x11d350
	static evalue_def_t evd_model, evd_skins;
	static evalue_def_t *last_evalue_def() { return &evd_skins; }
};

#endif
