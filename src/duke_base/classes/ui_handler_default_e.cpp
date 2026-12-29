// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_handler_default_e.h"
#include "p3/p3_system.h"
#include "game/gen/ui_window_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

const char *classname_ui_handler_default = "ui_handler_default";

ui_handler_default_e::ui_handler_default_e()
{
	silent_click_count = 0;
	accept_sound_count = 0;
	refuse_sound_count = 0;
	clock = 0;
	tooltip_view = -1;
}

void ui_handler_default_e::handler()
{
	float tdelta = (float)get_tdelta();
	ui_handler_e::handler();
	clock += tdelta;
	if (tooltip_view >= 0 && clock - tooltip_time >= 1.0f) {
		ui_view_e *view = window->find_view_by_id(tooltip_view);
		if (view && view->tooltip[0]) {
			char text[128];
			v_snprintf(text, sizeof(text), "<CENTER><FONT FACE=arial.font XSCALE=0.55 YSCALE=0.55 SPACING=1.5 TYPE=5>\\0%s</FONT></CENTER>", view->tooltip);
			text[sizeof(text) - 1] = 0;
			entity_base_t *tip = (entity_base_t *)ui_pget(1);
			if (tip) {
				tip->set_value("pml", text);
			}
		}
	}
}

void ui_handler_default_e::on_window_show()
{
	ui_handler_e::init();
	game_module->use_horizontal_menu_navigation = use_horizontal_tab_keys();
}

void ui_handler_default_e::on_window_hide()
{
	tooltip_view = -1;
	entity_base_t *tip = (entity_base_t *)ui_pget(1);
	if (tip) {
		tip->set_value("pml", "");
	}
}

bool ui_handler_default_e::handle_view_message(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_e::handle_view_message(view, message, data, extra);
	if (view && view->id > 0 && message == 56 && mouseover_sound && (view->type_user & 0x26)) {
		snd_play(mouseover_sound);
	}
	return false;
}

bool ui_handler_default_e::handle_view_id_message(int id, int message, void *data, void *extra)
{
	if (message == 0) {
		tooltip_view = id;
		tooltip_time = clock;
		return false;
	}
	if (message == 1 || message == 5) {
		tooltip_view = -1;
		entity_base_t *tip = (entity_base_t *)ui_pget(1);
		if (tip) {
			tip->set_value("pml", "");
		}
	}
	if (message == 5) {
		bool silent = false;
		bool accept = false;
		bool refuse = false;
		unsigned int i;
		for (i = 0; i < silent_click_count; i++) {
			if (silent_click_ids[i] == id) {
				silent = true;
				break;
			}
		}
		for (i = 0; i < accept_sound_count; i++) {
			if (accept_sound_ids[i] == id) {
				accept = true;
				break;
			}
		}
		for (i = 0; i < refuse_sound_count; i++) {
			if (refuse_sound_ids[i] == id) {
				refuse = true;
				break;
			}
		}
		if (!silent && click_sound) {
			snd_play(click_sound);
		}
		if (accept && accept_sound) {
			snd_play(accept_sound);
		}
		if (refuse && refuse_sound) {
			snd_play(refuse_sound);
		}
	}
	return false;
}

void ui_handler_default_e::on_window_attach()
{
	refuse_sound = snd_new("sounds/ui/int_nono.ogg", 0, (entity_proc_t *)-1);
	accept_sound = snd_new("sounds/ui/int_accept.ogg", 0, (entity_proc_t *)-1);
	click_sound = snd_new("sounds/ui/int_click.ogg", 0, (entity_proc_t *)-1);
	mouseover_sound = snd_new("sounds/ui/int_mouseover.ogg", 0, (entity_proc_t *)-1);
}

void ui_handler_default_e::on_window_detach()
{
	if (refuse_sound) {
		snd_delete(refuse_sound);
	}
	if (accept_sound) {
		snd_delete(accept_sound);
	}
	if (click_sound) {
		snd_delete(click_sound);
	}
	if (mouseover_sound) {
		snd_delete(mouseover_sound);
	}
}

