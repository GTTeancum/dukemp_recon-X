

// Names: see the header.
#include "game/gen/ui_handler_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/ui_window_e.h"

void ui_handler_e::init()
{
}

void ui_handler_e::on_window_attach()
{
}

void ui_handler_e::on_window_detach()
{
}

void ui_handler_e::on_window_show()
{
}

void ui_handler_e::on_window_hide()
{
}

void ui_handler_e::before_window_draw()
{
}

void ui_handler_e::on_window_focus()
{
}

void ui_handler_e::on_window_unfocus()
{
}

bool ui_handler_e::handle_view_id_message(int id, int message, void *data, void *extra)
{
	return false;
}

bool ui_handler_e::handle_view_message(ui_view_e *view, int message, void *data, void *extra)
{
	return false;
}

ui_handler_e::ui_handler_e()
{
	window = 0;
}

const char *ui_handler_e::get_classname()
{
	return "ui_handler";
}

void ui_handler_e::sig_system()
{
	if (pending_signal == SIG_term && window) {
		window->refs--;
		window = 0;
	}
	entity_t::sig_system();
}

void ui_handler_e::handler()
{
	entity_t::handler();
}

void ui_handler_e::set_window(ui_window_e *new_window)
{
	if (window) {
		window->refs--;
		window = 0;
	}
	if (new_window) {
		window = new_window;
		new_window->refs++;
	}
}
