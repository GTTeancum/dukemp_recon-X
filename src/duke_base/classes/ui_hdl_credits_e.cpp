// Names: see the header.
#include "game/menu_command.h"
#include <math.h>
#include <stdio.h>
#include "game/gen/ui_hdl_credits_e.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/gen/credits_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

ui_hdl_credits_e::ui_hdl_credits_e()
{
	credits = 0;
	lines[0] = "";
}

ui_hdl_credits_e::~ui_hdl_credits_e()
{
}

void ui_hdl_credits_e::on_window_attach()
{
	ui_handler_default_e::on_window_attach();
	window->set_id(999);
	credits_start_rect = window->find_view_by_id(10)->coords;
	time = 0;
}

void ui_hdl_credits_e::on_window_show()
{
	ui_handler_default_e::on_window_show();
	credits = 0;
	if (game_module->game->credits_start_time <= 0.0f) {
		time = 0;
	}
	last_line = -1;
	ui_text_e *view = (ui_text_e *)window->find_view_by_id(100);
	while (view) {
		last_line++;
		if (!lines[last_line].get_length()) {
			lines[last_line] = view->text;
		}
		view->text = "";
		view->on_view_changed(1);
		view = (ui_text_e *)window->find_view_by_id(101 + last_line);
	}
	position_credits();
}

void ui_hdl_credits_e::on_window_hide()
{
	ui_handler_default_e::on_window_hide();
}

void ui_hdl_credits_e::on_window_detach()
{
	ui_handler_default_e::on_window_detach();
}

bool ui_hdl_credits_e::handle_view_id_message(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::handle_view_id_message(id, message, data, extra);
	if (window && window->is_visible() && id == 999 && message == 50) {
		((ui_button_e *)window->find_view_by_id(1))->press_button();
		return true;
	}
	return false;
}

void ui_hdl_credits_e::handler()
{
	char str[1024];

	if (window && window->is_visible()) {
		if (last_line > -1 && time <= (last_line + 1) * 6.0f) {
			time += (float)server->loc_tdelta;
			window->find_view_by_id(10)->set_visible(false);
			if (window->find_view_by_id(20)) {
				window->find_view_by_id(20)->set_visible(true);
			}
			int line = (int)(time / 6.0f);
			float phase = (float)fmod(time, 6.0);
			for (int i = 0; i <= last_line; i++) {
				ui_text_e *view = (ui_text_e *)window->find_view_by_id(100 + i);
				if (view) {
					if (i == line) {
						int alpha;
						if (phase > 4.8f) {
							phase = (phase - 4.8f) / 1.2f;
							alpha = (int)((1.0f - phase) * 255.0f);
						} else if (phase < 0.6f) {
							phase /= 0.6f;
							alpha = (int)(phase * 255.0f);
						} else {
							alpha = 255;
						}
						sprintf(str, lines[i].get_text(), alpha << 24 | 0xffffff);
						view->text = str;
						view->on_view_changed(1);
						view->set_visible(true);
					} else {
						view->set_visible(false);
					}
				}
			}
			ui_handler_default_e::handler();
			return;
		}
		if (credits) {
			time += (float)credits->server->loc_tdelta * credits->roll_rate;
		} else {
			time += (float)server->loc_tdelta;
		}
		window->find_view_by_id(10)->set_visible(true);
		if (window->find_view_by_id(20)) {
			window->find_view_by_id(20)->set_visible(false);
		}
		if ((credits && get_credits_offset() < -3900.0f) || (!credits && get_credits_offset() < -4950.0f)) {
			if (credits) {
				credits->finish_credits();
				credits = 0;
			} else {
				time = 0;
			}
			game_module->game->credits_start_time = 0;
		}
		position_credits();
	}
	ui_handler_default_e::handler();
}

void ui_hdl_credits_e::position_credits()
{
	ui_view_e *view = window->find_view_by_id(10);
	if (view) {
		rect_t *rect = &view->coords;
		*rect = credits_start_rect;
		float offset = get_credits_offset();
		rect->t += offset;
		rect->b += offset;
		view->on_view_changed(1);
	}
}

float ui_hdl_credits_e::get_credits_offset()
{
	float t = time;
	if (last_line > -1) {
		t -= (last_line + 1) * 6.0f;
	}
	return 10.0f - t * 60.0f;
}
