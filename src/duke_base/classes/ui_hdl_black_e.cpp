// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_hdl_black_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

ui_hdl_black_e::ui_hdl_black_e()
{
	black_fade = 0;
	previous_black_fade = 0;
	sampled_black_fade = 0;
}

ui_hdl_black_e::~ui_hdl_black_e()
{
}

void ui_hdl_black_e::on_window_show()
{
	ui_handler_default_e::on_window_show();
	ui_view_e *view = window->find_view_by_id(2);
	if (view) {
		view->set_visible(0);
	}
	view = window->find_view_by_id(3);
	if (view) {
		view->set_visible(0);
	}
}

void ui_hdl_black_e::handler()
{
	ui_handler_default_e::handler();
	previous_black_fade = sampled_black_fade;
	sampled_black_fade = black_fade;
}

void ui_hdl_black_e::set_black_fade(float amount, bool show2, bool show3)
{
	char text[256];
	bool visible2 = false;
	bool visible3 = false;
	amount = V_MIN(1.0f, V_MAX(0.0f, amount));
	if (window) {
		ui_text_e *black = (ui_text_e *)window->find_view_by_id(1);
		ui_view_e *view2 = window->find_view_by_id(2);
		ui_view_e *view3 = window->find_view_by_id(3);
		if (view2) {
			visible2 = view2->is_visible();
		}
		if (view3) {
			visible3 = view3->is_visible();
		}
		if (black && view2 && view3) {
			if (amount != black_fade || visible2 != show2 || visible3 != show3) {
				if (amount > 0.0f) {
					unsigned int alpha = (unsigned int)(amount * 255.0f);
					if (alpha >= 255) {
						alpha = 255;
					}
					sprintf(text, "<IMG SRC=ui/shd_global/black_background.shd COLOR=%08X XSCALE=REPEAT YSCALE=REPEAT>", alpha << 24);
					black->set_visible(1);
					black->text = text;
					black->on_view_changed(1);
					if (amount >= 1.0f && show2) {
						view2->set_visible(1);
					} else {
						view2->set_visible(0);
					}
					if (amount >= 1.0f && show3) {
						view3->set_visible(1);
					} else {
						view3->set_visible(0);
					}
				} else {
					view2->set_visible(0);
					view3->set_visible(0);
					black->set_visible(0);
				}
				black_fade = amount;
			}
		}
	}
}

float ui_hdl_black_e::get_black_fade()
{
	return sampled_black_fade;
}
