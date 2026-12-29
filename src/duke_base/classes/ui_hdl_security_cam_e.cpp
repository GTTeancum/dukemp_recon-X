// Names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/ui_hdl_security_cam_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

void ui_hdl_security_cam_e::on_window_detach()
{
	ui_handler_default_e::on_window_detach();
}

void ui_hdl_security_cam_e::on_window_attach()
{
	ui_handler_default_e::on_window_attach();
}

ui_hdl_security_cam_e::ui_hdl_security_cam_e()
{
	memset(buttons, 0, sizeof(buttons));
}

ui_hdl_security_cam_e::~ui_hdl_security_cam_e()
{
}

void ui_hdl_security_cam_e::on_window_show()
{
	ui_handler_default_e::on_window_show();
	memset(buttons, 0, sizeof(buttons));
}

void ui_hdl_security_cam_e::handler()
{
	if (window && window->is_visible()) {
		if (!game_module->game || game_module->game->maps_asleep) {
			return;
		}
		for (int i = 0; i < 16; i++) {
			if (buttons[i] && !game_module->get_joystick_button(i)) {
				cmd_execute("ui h :securitycam");
				break;
			}
			buttons[i] = game_module->get_joystick_button(i);
		}
	}
	ui_handler_default_e::handler();
}

bool ui_hdl_security_cam_e::handle_view_message(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::handle_view_message(view, message, data, extra);
	if (window && window->is_visible() && view == window && (message == 11 || message == 51)) {
		cmd_execute("ui h :securitycam");
	}
	return false;
}
