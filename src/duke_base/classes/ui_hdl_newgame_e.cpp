// Names: see the header.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/ui_hdl_newgame_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_inputline_e.h"
#include "game/game_process.h"
#include "game/game_state.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include <ctype.h>

ui_hdl_newgame_e::ui_hdl_newgame_e()
{
}

ui_hdl_newgame_e::~ui_hdl_newgame_e()
{
}

void ui_hdl_newgame_e::on_window_show()
{
	ui_handler_default_e::on_window_show();
	ui_inputline_e *line = (ui_inputline_e *)window->find_view_by_id(3);
	if (line) {
		if (game_module->state->name[0]) {
			line->set_input(game_module->state->name);
		} else {
			line->set_input(game_module->game->find_unused_save_name());
		}
		line->set_cursor(strlen(line->get_text()), false);
	}
	ui_view_e *button = window->find_view_by_id(1);
	if (button) {
		window->set_focus(button);
	}
	accepted = false;
	game_module->game->set_maps_asleep(true);
}

void ui_hdl_newgame_e::on_window_hide()
{
	ui_handler_default_e::on_window_hide();
	game_module->game->set_next_mode(game_module->game->mode_after);
	if (game_module->game->next_mode == 7) {
		game_module->game->set_maps_asleep(false);
	}
	if (accepted && game_module->game->restart_game) {
		cmd_execute("restart");
	}
	game_module->game->restart_game = false;
}

bool ui_hdl_newgame_e::handle_view_id_message(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::handle_view_id_message(id, message, data, extra);
	if (message == 5) {
		switch (id) {
		case 1:
			start_game();
			break;
		case 2:
			cancel_new_game();
			break;
		case 3:
			if (window->selected_view->id == 1) {
				start_game();
			} else if (window->selected_view->id == 2) {
				cancel_new_game();
			}
			break;
		}
	}
	return false;
}

bool ui_hdl_newgame_e::handle_view_message(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::handle_view_message(view, message, data, extra);
	if (message == 11 || message == 10) {
		ui_inputline_e *line = (ui_inputline_e *)window->find_view_by_id(3);
		if (line) {
			char str[256];
			strcpy(str, line->get_text());
			for (int i = strlen(str) - 1; i >= 0; i--) {
				if (!isalnum(str[i]) && str[i] != ' ') {
					strcpy(&str[i], &str[i + 1]);
					line->set_input(str);
					line->set_cursor(strlen(str), false);
				}
			}
		}
	}
	return false;
}

void ui_hdl_newgame_e::start_game()
{
	game_state_t *state = game_module->state;

	if (window->is_visible()) {
		char str[256];
		ui_inputline_e *line = (ui_inputline_e *)window->find_view_by_id(3);
		if (line) {
			if (!line->get_text()[0]) {
				return;
			}
			strcpy(str, line->get_text());
		} else {
			strcpy(str, game_module->game->find_unused_save_name());
		}
		if (stricmp(state->name, str)) {
			state->has_quicksave = false;
		}
		strcpy(state->name, str);
		game_module->game->save_progress(0);
		game_module->game->save_progress(1);
		accepted = true;
		cmd_execute("escape");
	}
}

void ui_hdl_newgame_e::cancel_new_game()
{
	cmd_execute("escape");
}
