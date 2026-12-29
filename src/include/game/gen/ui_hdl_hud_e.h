// ui_hdl_hud: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_UI_HDL_HUD_E_H
#define GAME_UI_HDL_HUD_E_H
#include "game/gen/ui_handler_default_e.h"
#include "game/player_stats.h"

class ui_hdl_hud_e : public ui_handler_default_e {	// size 0x1968
public:
	player_stats_t shown;	// 0x1d4: the values on the screen
	float field_330;	// 0x330
	float boss_bar;	// 0x334: 0 hidden, 1 visible
	float shown_boss_bar;	// 0x338
	dstring_t texts[256];	// 0x33c: by identifier
	rect_t places[256];	// 0x73c: by identifier
	rect_t frame_places[32];	// 0x173c: identifiers from 300
	struct {
		int unk_0;
		int unk_4;
		bool unk_8;
	} field_193c[3];
	int ammo_width;	// 0x1960
	int power_width;	// 0x1964
	ui_hdl_hud_e();
	virtual ~ui_hdl_hud_e();
	virtual void handler();
	virtual void on_window_attach();
	virtual void on_window_show();
	void set_map_info_line(const char *text, int line);	// 0xa12e0: line of the map information
	void clear_map_info();	// 0xa1350: clear the map information
	void set_hud_children_visible(bool on);	// 0xa2840: show all views
	bool has_weapon_for_ammo(int ammo);	// 0xa2890: has the player a weapon with this ammunition?
	unsigned int blend_color(unsigned int from, unsigned int to, float t);	// 0xa28d0: colour between two others
};

#endif
