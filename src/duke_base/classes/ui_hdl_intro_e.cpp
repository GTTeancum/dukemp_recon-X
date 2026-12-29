// Names: see the header.
#include "game/menu_command.h"
#include <stdio.h>
#include "game/gen/ui_hdl_intro_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

void ui_hdl_intro_e::on_window_detach()
{
	ui_handler_default_e::on_window_detach();
}

ui_hdl_intro_e::ui_hdl_intro_e()
{
	page = 0;
	fade = 0;
	fade_in_phase = 0;
}

ui_hdl_intro_e::~ui_hdl_intro_e()
{
}

// Keeps the texts of all pages; update_intro_fade uses them as formats for the color of the fade.
void ui_hdl_intro_e::on_window_attach()
{
	ui_handler_default_e::on_window_attach();
	for (int i = 0; i < 32; i++) {
		int count = 0;
		ui_view_e *view = window->find_view_by_id(i);

		if (view) {
			for (entity_base_t *child = view->child_list; child; child = child->next_in_context) {
				ui_text_e *text = (ui_text_e *)child;

				if (text)
					lines[i][count++] = text->text;
			}
		}
	}
}

void ui_hdl_intro_e::on_window_show()
{
	page = 0;
	fade = 0;
	fade_in_phase = 0;
	update_intro_fade();
	ui_handler_default_e::on_window_show();
}

void ui_hdl_intro_e::on_window_hide()
{
	ui_handler_default_e::on_window_hide();
	game_module->game->set_next_mode(5);
	fade_in_phase = 0;
	fade = 0;
}

void ui_hdl_intro_e::handler()
{
	if (window->is_visible()) {
		update_intro_fade();
	}
	ui_handler_default_e::handler();
}

bool ui_hdl_intro_e::handle_view_message(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::handle_view_message(view, message, data, extra);
	if (message == 11) {
		if (!window->find_view_by_id(++page)) {
			cmd_execute("ui h :screen");
			return false;
		}
		fade = 1.0f;
		fade_in_phase = 1;
	}
	return false;
}

void ui_hdl_intro_e::update_intro_fade()
{
	char str[256];

	if (fade_in_phase == 0) {
		if (fade == 0.0f) {
			page++;
			if (!window->find_view_by_id(page)) {
				cmd_execute("ui h :screen");
			}
			fade_in_phase = 1;
		}
		fade = V_MAX(0.0f, fade - (float)server->loc_tdelta);
	} else {
		if (fade > 3.5f) {
			fade_in_phase = 0;
		}
		fade += (float)server->loc_tdelta;
	}
	for (int i = 0; i < 32; i++) {
		ui_view_e *group = window->find_view_by_id(i);
		if (group) {
			int j = 0;
			ui_text_e *view = (ui_text_e *)group->child_list;
			while (view) {
				float level = i == page ? V_MIN(1.0f, V_MAX(0.0f, fade)) : 0.0f;
				sprintf(str, lines[i][j++].get_text(), (int)(level * 255.0f) << 24 | 0xffffff);
				if (view->text.get_text() != str) {
					view->on_view_changed(1);
				}
				view->text = str;
				view = (ui_text_e *)view->next_in_context;
			}
		}
	}
}
