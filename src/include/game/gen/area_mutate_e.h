// area_mutate: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_AREA_MUTATE_E_H
#define GAME_AREA_MUTATE_E_H
#include "game/gen/area_active_e.h"

extern const char *classname_area_mutate;

class area_mutate_e : public area_active_e {	// size 0xaf4
public:
	area_mutate_e();
	virtual ~area_mutate_e();
	virtual const char *get_classname() { return classname_area_mutate; }
	virtual const char *get_default_name() { return classname_area_mutate; }
	virtual void c_handler();
};

#endif
