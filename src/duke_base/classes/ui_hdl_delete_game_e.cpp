// Names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include <stdio.h>
#include <string.h>
#include "game/gen/ui_hdl_delete_game_e.h"
#include "game/gen/ui_window_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include "game/gen/ui_text_e.h"
#include "game/gen/ui_hdl_loadgame_e.h"

void ui_hdl_delete_game_e::on_window_hide()
{
	ui_handler_default_e::on_window_hide();
}

ui_hdl_delete_game_e::ui_hdl_delete_game_e()
{
}

ui_hdl_delete_game_e::~ui_hdl_delete_game_e()
{
}

void ui_hdl_delete_game_e::on_window_show()
{
	char str[256];

	ui_handler_default_e::on_window_show();
	ui_text_e *question = (ui_text_e *)window->find_view_by_id(3);
	if (question) {
		sprintf(str, "<FONT FACE=help.font><CENTER>@@i_delete_q@@<br> <br> %s</CENTER></FONT>", game_module->get_game()->delete_name.get_text());
		question->text = str;
		question->on_view_changed(1);
	}
	ui_view_e *button = window->find_view_by_id(1);
	if (button) {
		window->set_focus(button);
	}
}

bool ui_hdl_delete_game_e::handle_view_id_message(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::handle_view_id_message(id, message, data, extra);
	if (message == 5) {
		switch (id) {
		case 1:
			close_delete_prompt();
			break;
		case 2:
			confirm_delete();
			break;
		}
	}
	return false;
}

bool ui_hdl_delete_game_e::handle_view_message(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::handle_view_message(view, message, data, extra);
	if (message == 10) {
		const char *key = inp_trigger(*(unsigned short *)data)->key;
		if (!strcmp(key, "y") || !strcmp(key, "Y")) {
			if (click_sound) {
				snd_play(click_sound);
			}
			confirm_delete();
		} else if (!strcmp(key, "n") || !strcmp(key, "N")) {
			if (click_sound) {
				snd_play(click_sound);
			}
			close_delete_prompt();
			return false;
		}
	}
	return false;
}

void ui_hdl_delete_game_e::confirm_delete()
{
	if (window->is_visible()) {
		if (game_module->get_game()->delete_name.get_length() > 0) {
			char path[256];
			sprintf(path, "save/%s.sav", game_module->get_game()->delete_name.get_text());
			strlwr(path);
			vfs_unlink(path);
			game_module->get_game()->delete_name = "";
		}
		close_delete_prompt();
	}
}

void ui_hdl_delete_game_e::close_delete_prompt()
{
	ui_window_e *screen = ui_wget("screen", 0, 1);
	if (screen && !strcmp(screen->name, "menu_loadgame")) {
		((ui_hdl_loadgame_e *)screen->handler_entity)->refresh_load_menu();
	}
	cmd_execute("escape");
}

bool ui_hdl_delete_game_e::use_horizontal_tab_keys()
{
	return true;
}
