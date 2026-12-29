// What the player of the game can do now, for the controls for fingers (engine/touch.cpp). Called at the end of game_base_proc_t::handler, once in
// a frame, through port/overlay.json. It only reads the game: every function called here is one that the game itself asks without a consequence.
// Which state of the player reads which impulse: docs/TOUCH.md.
#ifndef TOUCH_SITUATION_H
#define TOUCH_SITUATION_H
#include "game/gen/activated_item_e.h"
#include "game/gen/actor_proj_pbomb_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/area_switch_e.h"
#include "game/gen/area_teleport_e.h"
#include "game/gen/security_camera_e.h"
#include "game/gen/ui_button_group_e.h"
#include "game/gen/ui_hdl_part_end_e.h"
#include "game/gen/ui_window_e.h"

// Whether the entity waits for the player to use it. can_show_use_hint is the question of the game for its hint arrows; it knows neither the
// ladders nor the condition that some of them want him to stand on the ground. For those see player_state_3_t::check_interactions and area_ladder_e::can_grab_ladder.
static bool touch_usable(actor_player_e *p, entity_t *e, port_use_t *use)
{
	if (((player_state_3_t *)p->states[3])->can_show_use_hint(p, e)) {
		bool area_switch = (e->type & 0x20) && (e->type_user & 0x20);
		*use = (e->type & 0x20) && !area_switch ? PU_WAY : PU_HAND;
		return area_switch || p->on_ground;
	}
	if ((e->type & 0x20) && (e->type_user & 0x40) && !(e->type_user & 0x20) && ((area_active_e *)e)->area_active.value && ((area_active_e *)e)->overlaps_entity(p)) {
		area_ladder_e *ladder = (area_ladder_e *)e;
		bool below_top = false;
		*use = PU_LADDER_UP;
		if (ladder->inside(p->get_world_pos() + vec3_t(0.0f, p->mass.dimensions[1], 0.0f)))
			return true;
		*use = PU_LADDER_DOWN;
		return ladder->is_above_ladder_bottom(p, &below_top) && below_top;
	}
	return false;
}

static bool touch_bombs_lie(actor_player_e *p)  // detonate_pipebombs of the player explodes them
{
	bool found = false;
	spawn_search("s=%d?t=%d?Y=%d", p->sid, 1, 0x400);
	for (entity_t *e = spawn_search_get(); e && !found; e = spawn_search_get())
		found = e->get_classname() == classname_actor_proj_pbomb;
	spawn_search_stop();
	return found;
}

P3_IF(ui_window_e *, ui_wfocused, ());

static const void *touch_open_group()
{
	ui_window_e *w = ui_wfocused ? ui_wfocused() : 0;
	for (entity_base_t *e = w ? w->child_list : 0; e; e = e->next_in_context)
		if (!strcmp(e->get_classname(), "ui_button_group") && ((ui_button_group_e *)e)->mouse_inside)
			return e;
	return 0;
}

static void touch_situation(game_base_proc_t *game)
{
	static float still;  // seconds without an action
	port_situation_t &s = port_situation;
	int offer = 0;
	entity_t *e = wm_get_input ? wm_get_input(0) : 0;
	actor_player_e *p = e && (e->type & 2) && (e->type_user & 0x100) ? (actor_player_e *)e : 0;

	s.frame++;
	s.menu = game->mode == 6 || game->mode == 10;
	s.over_game = game->mode == 10 && game->world;  // as game_base_proc_t::cmd_escape
	s.group = touch_open_group();
	s.state = -1;
	s.skip = s.jetpack = false;
	s.weapons = 0;
	if (game->mode != 7 || !game->world || game->demo_file) {  // no game, or a demo: the menu can still be opened
		s.paused = false;
		s.offer = PO_MENU;
		return;
	}
	s.paused = s.paused && game->maps_asleep;
	if (s.paused) {
		game_module->show_hud_message("PAUSED", 1.0f);  // a message fades in its last second, so this one does when the game goes on
		s.offer = PO_GO | PO_MENU;
		return;
	}
	// The results of a part, and the story after them: both say "press any key". Whatever state the player is still in, there is nothing else to do.
	ui_window_e *results = game->maps_asleep ? 0 : ui_wget("system_game2", "partend", 1);
	if (results && results->handler_entity) {
		s.offer = ((ui_hdl_part_end_e *)results->handler_entity)->state >= 2 ? PO_GO : 0;  // before that they are not on the screen yet
		return;
	}
	if (!p || !p->live_stats || p->server != game->world || game->maps_asleep || game->map_entry_step != 0xff) {
		s.offer = 0;
		return;
	}
	s.state = p->state_id;
	bool acts = !p->is_suspended && p->live_stats->health > 0;
	if (acts) {
		switch (p->state_id) {
		case 1: case 2:
			offer = PO_MENU;
			break;
		case 3: case 14: case 15:
			offer = PO_PAD | PO_JUMP | PO_FIRE | PO_KICK;
			break;
		case 4: case 5: case 7: case 9: case 11:  // he moves by himself; what the thumb holds counts right after
			offer = PO_PAD;
			break;
		case 6: case 10: case 17:
			offer = PO_PAD | PO_JUMP | PO_FIRE;
			break;
		case 8:
			offer = PO_PAD | PO_JUMP;
			break;
		case 12:
			offer = PO_PAD | PO_JUMP | PO_FIRE;
			s.jetpack = true;
			break;
		case 13: case 16:
			offer = PO_PAD | PO_FIRE;
			break;
		}
		if (p->state_id == 3 && p->main_anim_state == 4)  // crouches
			offer &= ~PO_KICK;
	}
	if (offer & PO_PAD) {
		offer |= PO_MENU;
		if (p->state_id == 3) {
			spawn_search("s=%d?g=%d", p->sid, 0xe1);  // as player_state_3_t::check_interactions
			for (e = spawn_search_get(); e && !(offer & PO_USE); e = spawn_search_get())
				if (touch_usable(p, e, &s.use))
					offer |= PO_USE;
			spawn_search_stop();
		} else if (p->state_id == 11 && p->use_target && (p->use_target->type & 0x20) && !((area_switch_e *)p->use_target)->switch_type) {
			offer |= PO_USE;  // the only switch that is held
			s.use = PU_HAND;
		}
		if (p->state_id != 9) {
			const player_stats_t *stats = p->live_stats;
			s.weapon = p->pending_weapon ? p->pending_weapon->weapon : stats->weapon;
			for (int i = 0; i < 8; i++)
				if (stats->have_weapon[i] && stats->ammo[weapon_ammo[i]] >= weapon_shot_ammo[i])
					s.weapons |= 1 << i;
			if (s.weapons & ~(1 << s.weapon))
				offer |= PO_WEAPON;
			if ((stats->have_weapon[1] && p->get_ammo_count(weapon_ammo[1]) > 0) || touch_bombs_lie(p))
				offer |= PO_BOMB;
		}
		// While the button is held the directions turn the camera and move nobody.
		if (p->input_bits & ~(PI_LOOK | (p->input_bits & PI_LOOK ? PI_LEFT | PI_RIGHT | PI_UP | PI_DOWN : 0)))
			still = 0.0f;
		else
			still += p->server->loc_tdelta;
		if (still > 0.6f && (p->state_id == 3 || p->state_id == 6 || p->state_id == 8 || p->state_id == 10))
			offer |= PO_LOOK;
	} else if (!offer) {
		e = wm_get_object(0);
		security_camera_e *view = e && e->get_classname() == classname_security_camera && ((security_camera_e *)e)->active.value ? (security_camera_e *)e : 0;
		// The views that a key ends: with a window that says "press any key" (ui_hdl_security_cam_e), or by an impulse (security_camera_e::c_handler).
		bool window = view && view->overlay && view->overlay_any_key && ui_wget("securitycam", 0, 1);
		s.skip = !window && game->skipable_script;
		if (window || s.skip || (view && view->manual_release && !p->is_suspended))
			offer |= PO_GO;
	}
	s.offer = offer;
}

#endif
