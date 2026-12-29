// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_hdl_mainmenu_e.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

void ui_hdl_mainmenu_e::on_window_hide()
{
	ui_handler_default_e::on_window_hide();
}

void ui_hdl_mainmenu_e::on_window_detach()
{
	ui_handler_default_e::on_window_detach();
}

void ui_hdl_mainmenu_e::handler()
{
	ui_handler_default_e::handler();
}

void ui_hdl_mainmenu_e::on_window_show()
{
	ui_handler_default_e::on_window_show();
}

ui_hdl_mainmenu_e::ui_hdl_mainmenu_e()
{
}

ui_hdl_mainmenu_e::~ui_hdl_mainmenu_e()
{
}

void ui_hdl_mainmenu_e::on_window_attach()
{
	ui_handler_default_e::on_window_attach();
}

bool ui_hdl_mainmenu_e::handle_view_id_message(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::handle_view_id_message(id, message, data, extra);
	if (message == 5) {
		switch (id) {
		case 11:
			cmd_execute("new 0");
			break;
		case 12:
			cmd_execute("new 1");
			break;
		case 13:
			cmd_execute("new 2");
			break;
		case 5:
			cmd_execute("ui s quit:screen:ui_hdl_quit ui/scripts/scr_quit.sc");
			break;
		case 9:
			game_module->is_replay_selection = false;
			break;
		case 10:
			game_module->is_replay_selection = true;
			break;
		}
	}
	return false;
}
