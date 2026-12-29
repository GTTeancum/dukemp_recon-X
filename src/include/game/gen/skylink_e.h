// skylink: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_SKYLINK_E_H
#define GAME_SKYLINK_E_H
#include "game/gen/portal_base_e.h"

class skylink_e : public portal_base_e {	// size 0x13fc
public:
	char world_name[1024];	// 0xb04
	char portal_name[1024];	// 0xf04
	char unk_1304[12];
	axial_t sky_transform;	// 0x1310
	bool start_active;	// 0x1390
	pin_t active;	// 0x1394
	skylink_e();
	virtual evalue_def_t *get_evalue_root();
	virtual const char *get_classname();
	virtual const char *get_default_name() { return "sky_link"; }
	virtual void pre_init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw_portals(const vec3_t &, bool);
	static evalue_def_t evd_world_name, evd_portal_name, evd_start_active;
	static evalue_def_t *last_evalue_def() { return &evd_start_active; }
};

#endif
