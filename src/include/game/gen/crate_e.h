// crate: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_CRATE_E_H
#define GAME_CRATE_E_H
#include "game/gen/actor_exploder_e.h"

extern const char *classname_crate;

class crate_e : public actor_exploder_e {	// size 0xc84
public:
	crate_e();
	virtual ~crate_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_crate_type; }
	virtual const char *get_classname() { return classname_crate; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_init();
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual const char *get_default_name() { return classname_crate; }
	virtual void init();
	virtual const char *get_damage_effect_script(float *a1);
	virtual void break_open();
	static evalue_def_t evd_crate_type;
	static evalue_def_t *last_evalue_def() { return &evd_crate_type; }
};

#endif
