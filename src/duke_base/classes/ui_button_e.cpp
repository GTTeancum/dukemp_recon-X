// Names: see the header.
#include "game/ui_event.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_system.h"
#include "p3/p3_containers.h"
#include <string.h>
#include "game/api.h"
#include "game/gen/ui_window_e.h"
#include <stddef.h>
#include "game/ui_draw.h"


evalue_def_t ui_button_e::evd_n_pml = { ui_view_e::last_evalue_def(), "n_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_button_e, n_pml), offsetof(ui_button_e, n_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_s_pml = { &ui_button_e::evd_n_pml, "s_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_button_e, s_pml), offsetof(ui_button_e, s_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_s2_pml = { &ui_button_e::evd_s_pml, "s2_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_button_e, s2_pml), offsetof(ui_button_e, s2_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_d_pml = { &ui_button_e::evd_s2_pml, "d_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_button_e, d_pml), offsetof(ui_button_e, d_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_p_pml = { &ui_button_e::evd_d_pml, "p_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_button_e, p_pml), offsetof(ui_button_e, p_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_commands = { &ui_button_e::evd_p_pml, "commands", 0, "", ET_STRING, 0x0, sizeof(dstring_t), 16, offsetof(ui_button_e, commands), -1, offsetof(ui_button_e, commands_count), 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_type = { &ui_button_e::evd_commands, "type", 0, "", ET_STRING, 0x0, 16, -1, offsetof(ui_button_e, type), -1, -1, 0, ME_STRING, 0 };

ui_button_e::ui_button_e()
{
	button_type = 0;
	n_pml_flags = 0;
	s_pml_flags = 0;
	s2_pml_flags = 0;
	d_pml_flags = 0;
	p_pml_flags = 0;
	type[0] = 0;
	commands_count = 0;
	pushed = false;
	has_pml_bounds = false;
	for (int i = 0; i < 5; i++) {
		cached[i] = false;
	}
	type_user |= 2;
}

evalue_def_t *ui_button_e::get_evalue_root()
{
	return &evd_type;
}

const char *ui_button_e::get_classname()
{
	return "ui_button";
}

ui_button_e::~ui_button_e()
{
}

void ui_button_e::draw_view()
{
	ui_view_e::draw_view();
	if (!(window && window->field_20c) && !has_pml_bounds && !area_set) {
		ui_set_pml_ref(this);
		pml_set_bounds(&screen_coords);
		rect_t bounds, other;
		pml_get_bounds(p_pml.get_text(), &bounds);
		pml_get_bounds(s_pml.get_text(), &other);
		bounds.unite(&other);
		pml_get_bounds(s2_pml.get_text(), &other);
		bounds.unite(&other);
		pml_get_bounds(n_pml.get_text(), &other);
		bounds.unite(&other);
		pml_get_bounds(d_pml.get_text(), &other);
		bounds.unite(&other);
		screen_area = bounds;
		area.l = csystem_width(screen_area.l - screen_coords.l) + coords.l;
		area.r = csystem_width(screen_area.width()) + area.l;
		area.b = csystem_height(screen_area.b - screen_coords.b) + coords.b;
		area.t = csystem_height(screen_area.height()) + area.b;
		has_pml_bounds = true;
	}
	if (!is_visible()) {
		return;
	}
	if (dynamic_csystem || !(cached[0] && cached[1] && cached[2] && cached[3] && cached[4])) {
		ui_set_pml_ref(this);
		if (dynamic_csystem || !cached[0]) {
			pml_set_bounds(&screen_coords);
			pml_render(n_pml.get_text());
			pml_buffer_get(&buffers[0]);
			cached[0] = true;
		}
		if (dynamic_csystem || !cached[1]) {
			pml_set_bounds(&screen_coords);
			pml_render(s_pml.get_text());
			pml_buffer_get(&buffers[1]);
			cached[1] = true;
		}
		if (dynamic_csystem || !cached[2]) {
			pml_set_bounds(&screen_coords);
			pml_render(s2_pml.get_text());
			pml_buffer_get(&buffers[2]);
			cached[2] = true;
		}
		if (dynamic_csystem || !cached[3]) {
			pml_set_bounds(&screen_coords);
			pml_render(p_pml.get_text());
			pml_buffer_get(&buffers[3]);
			cached[3] = true;
		}
		if (dynamic_csystem || !cached[4]) {
			pml_set_bounds(&screen_coords);
			pml_render(d_pml.get_text());
			pml_buffer_get(&buffers[4]);
			cached[4] = true;
		}
	}
	if (is_enabled()) {
		if (pushed) {
			if (type && is_selected() && s2_pml.get_text()[0]) {
				pml_buffer_flush(&buffers[2], 0, 0);
			} else {
				pml_buffer_flush(&buffers[3], 0, 0);
			}
		} else if (is_selected()) {
			pml_buffer_flush(&buffers[1], 0, 0);
		} else {
			pml_buffer_flush(&buffers[0], 0, 0);
		}
	} else {
		pml_buffer_flush(&buffers[4], 0, 0);
	}
}

void ui_button_e::handler()
{
	ui_view_e::handler();
	if ((n_pml_flags & 4) || (s_pml_flags & 4) || (s2_pml_flags & 4) || (p_pml_flags & 4) || (d_pml_flags & 4)) {
		n_pml_flags &= ~4;
		s_pml_flags &= ~4;
		s2_pml_flags &= ~4;
		p_pml_flags &= ~4;
		d_pml_flags &= ~4;
		on_view_changed(0x10);
	}
}

void ui_button_e::handle_ui_event(ui_event_t *event)
{
	ui_view_e::handle_ui_event(event);
	if (window && window->field_20c) {
		return;
	}
	if (!is_selected()) {
		return;
	}
	if (button_type == 1) {
		if (ui_get_ctrlcallback()(event) & 1) {
			press_button();
			event->type = UIE_NONE;
		}
	} else if (button_type == 2) {
		if (ui_get_ctrlcallback()(event) & 1) {
			press_button();
			event->type = UIE_NONE;
		}
	} else if (button_type == 0) {
		if (ui_get_ctrlcallback()(event) & 1) {
			set_pushed(true);
			event->type = UIE_NONE;
		}
		if (ui_get_ctrlcallback()(event) & 2) {
			press_button();
			event->type = UIE_NONE;
		}
	}
}

void ui_button_e::init()
{
	ui_view_e::init();
	if (!stricmp(type, "check")) {
		button_type = 1;
	} else if (!stricmp(type, "radio")) {
		button_type = 2;
	}
}

bool ui_button_e::is_pushed()
{
	return pushed;
}

bool ui_button_e::set_pushed(bool on)
{
	bool old = pushed;
	pushed = on;
	if (button_type == 2 && owner && on) {
		for (entity_base_t *e = owner->child_list; e; e = e->next_in_context) {
			if (e != this && (e->type_user & 2)) {
				((ui_button_e *)e)->set_pushed(false);
			}
		}
	}
	return old;
}

void ui_button_e::set_button_command(int index, const char *command)
{
	if (index < 0) {
		for (int i = 0; i < 16; i++) {
			commands[i].set("");
		}
	} else {
		evd_commands.set(this, &evd_commands, index % 16, command);
	}
}

bool ui_button_e::run_view_command(const char *command)
{
	bool handled = ui_view_e::run_view_command(command);
	if (handled) {
		return handled;
	}
	arg_t args;
	args.separate(command, ' ', -1, true, false);
	if (args.argc == 3 && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "push")) {
		set_pushed(v_atoi(args.argv[2]) != 0);
		return true;
	}
	if ((args.argc == 3 || args.argc == 4) && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "set_cmd")) {
		set_button_command(v_atoi(args.argv[2]), args.argv[3]);
		return true;
	}
	if (args.argc == 2 && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "press")) {
		press_button();
		return true;
	}
	return false;
}

void ui_button_e::press_button()
{
	if (button_type == 1) {
		set_pushed(!is_pushed());
	} else if (button_type == 2) {
		set_pushed(true);
	} else {
		set_pushed(false);
	}
	dispatch_view_message(this, 5, 0, 0);
	for (int i = 0; !(window && window->field_20c) && i < 16 && commands[i].get_text()[0]; i++) {
		run_view_command(commands[i].get_text());
	}
}

void ui_button_e::on_view_changed(int flags)
{
	if (flags & 0x1d) {
		has_pml_bounds = false;
	}
	if (flags & 0x11) {
		for (int i = 0; i < 5; i++) {
			cached[i] = false;
		}
	}
	ui_view_e::on_view_changed(flags);
}

bool ui_button_e::dispatch_view_message(ui_view_e *view, int message, void *data, void *extra)
{
	if (message == 1 && !button_type) {
		set_pushed(0);
	}
	return ui_view_e::dispatch_view_message(view, message, data, extra);
}
