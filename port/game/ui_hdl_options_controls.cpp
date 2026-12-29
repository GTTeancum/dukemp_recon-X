// OPTIONS, CONTROLS: takes the place of src/duke_base/classes/ui_hdl_options_controls_e.cpp. The window of the original and its script, with twelve lines, but
// for all actions (include/actions.h), and with two more pages: the gamepad, and the controls on the screen. docs/CONTROLS.md
#include "game/menu_command.h"
#include "game/gen/ui_hdl_options_controls_e.h"
#include <stdio.h>
#include <string.h>
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_menuitem_e.h"
#include "game/gen/ui_text_e.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "p3/p3_asm.h"
#include "game/api.h"
#include "game/ui_draw.h"
#include "p3/if_inp.h"
#include "game/gen/game_module_t.h"
#include "actions.h"

// Numbers of the script
enum { ACCEPT = 30, DEFAULTS = 40, PAGE = 55, HEAD = 65, UP = 20, DOWN = 21, MESSAGE = 22, LABEL = 100, ITEM = 200, LINES = 12, TOP = 112, HEIGHT = 21 };
enum { PAGE_ACTIONS, PAGE_PAD, PAGE_TOUCH };
static const float SCALE = 0.37f, LABEL_END = 215.0f, ITEM_LEFT = 225.0f, ITEM_END = 600.0f;
static const double ASK_TIME = 8.0, SAY_TIME = 4.0;  // seconds

// Where the player was; the window is made anew each time
static int last_page, last_first[3], last_row[3];

enum { ROW_PAD, ROW_LAYOUT, ROW_FEEDBACK, ROW_DEAD, ROW_DEAD2, PAD_ROWS };
enum { ROW_PRESET, ROW_SIZE, ROW_ALPHA, ROW_MIRROR, ROW_ALL, ROW_PLACES, TOUCH_ROWS };  // and one for each action that can have a button

ui_hdl_options_controls_e::ui_hdl_options_controls_e()
{
	page = rows = first = 0;
	asking = -1;
	pads = -1;
	asked_time = said_time = blink_time = 0;
}

ui_hdl_options_controls_e::~ui_hdl_options_controls_e()
{
	port_input->capture(false);
}

static int own_action(int row)  // of the lines behind TOUCH_ROWS: all but the menu, which always has its place
{
	for (int i = 0; i < port_input->count(); i++)
		if (strcmp(port_input->action(i)->what, "escape") && row-- == 0)
			return i;
	return -1;
}

static int number(const char *name)
{
	cvar_t *v = cvar_get(name);
	return v ? v_atoi(v->get_value()) : 0;
}

static void set_number(const char *name, int n)
{
	char str[16];
	sprintf(str, "%d", n);
	cvar_get(name)->set(str);
}

// The text in the font of the lines, smaller if it is wider than this
static void fit(ui_view_e *view, char *line, const char *text, float width, int type)
{
	char str[256];
	float scale = SCALE;
	rect_t bounds, wide = view->screen_coords;

	sprintf(str, "<FONT FACE=main_buttons.font XSCALE=%f YSCALE=%f>%s</FONT>", scale, scale, text);
	ui_set_pml_ref(view);
	wide.r = wide.l + 20.0f;
	pml_set_bounds(&wide);
	pml_get_bounds(str, &bounds);
	float now = view->csystem_width(bounds.width());
	if (now > width)
		scale *= width / now;
	sprintf(line, "<FONT FACE=main_buttons.font XSCALE=%f YSCALE=%f%s>%s</FONT>", scale, SCALE, type ? " TYPE=1" : "", text);
}

void ui_hdl_options_controls_e::set_line(ui_view_e *view, const char *text, const char *right, bool bright)
{
	ui_menuitem_e *item = (ui_menuitem_e *)view;
	char str[1024];

	for (int type = 0; type < 2; type++) {
		float width = item->coords.r - item->coords.l;
		fit(item, str, text, right[0] ? 0.5f * width - 5.0f : width, type);
		if (right[0]) {
			strcat(str, "<RIGHT>");
			fit(item, str + strlen(str), right, 0.5f * width - 5.0f, type);
			strcat(str, "</RIGHT>");
		}
		if (type)
			item->s_pml = str;
		else
			item->n_pml = str;
		if (type == (int)bright)
			item->d_pml = str;
	}
	item->on_view_changed(1);
}

static void set_label(ui_view_e *view, const char *text)
{
	char title[256], line[512], str[600];

	if (!view)
		return;
	str[0] = 0;
	if (text[0]) {
		sprintf(title, "%s :", text);
		fit(view, line, title, LABEL_END - 5.0f, 0);
		sprintf(str, "<RIGHT>%s</RIGHT>", line);
	}
	((ui_text_e *)view)->text = str;
	view->on_view_changed(1);
}

static void set_big(ui_view_e *view, const char *text, bool right)
{
	ui_menuitem_e *item = (ui_menuitem_e *)view;
	char str[256];

	if (!item)
		return;
	sprintf(str, right ? "<FONT FACE=main_buttons.font><RIGHT>%s</RIGHT></FONT>" : "<FONT FACE=main_buttons.font>%s</FONT>", text);
	item->n_pml = str;
	sprintf(str, right ? "<FONT FACE=main_buttons.font TYPE=1><RIGHT>%s</RIGHT></FONT>" : "<FONT FACE=main_buttons.font TYPE=1>%s</FONT>", text);
	item->s_pml = str;
	item->on_view_changed(1);
}

// The arrows of LOAD GAME, beside the first and the last line
extern "C" void (*srv_spawn_child_string)();

static void make_arrow(ui_window_e *window, int id, float top, const char *shader)
{
	char str[512];

	if (window->find_view_by_id(id))
		return;
	sprintf(str, "spawn ui_menuitem {\ncsystem:\"0 0 640 480\"\ncoords:\"606 %f 638 %f\"\nid:\"%d\"\n"
		"n_pml:\"<COLOR VALUE=FFC0C0C0><IMG SRC=%s XSCALE=STRETCH YSCALE=STRETCH>\"\ns_pml:\"<IMG SRC=%s XSCALE=STRETCH YSCALE=STRETCH>\"\n}\n", top, top + 32.0f, id, shader, shader);
	ui_view_e *view = (ui_view_e *)((entity_t *(*)(entity_proc_t *, const char *, const char *, bool))srv_spawn_child_string)((entity_proc_t *)process_get("__ui_proc"), str, 0, false);
	if (!view)
		return;
	view->set_id(id);
	((ui_group_e *)window)->insert(view, 0);
	view->on_view_changed(9);
}

static ui_view_e *text_at(ui_window_e *window, float top)  // those of the script without a number
{
	for (entity_base_t *e = window->child_list; e; e = e->next_in_context)
		if (!strcmp(e->get_classname(), "ui_text") && ((ui_view_e *)e)->id < 0 && ((ui_view_e *)e)->coords.t == top)
			return (ui_view_e *)e;
	return 0;
}

void ui_hdl_options_controls_e::on_window_show()
{
	ui_handler_default_e::on_window_show();
	make_arrow(window, UP, (float)TOP, "ui/shd_global/arrow_up.shd");
	make_arrow(window, DOWN, (float)(TOP + LINES * HEIGHT - 32), "ui/shd_global/arrow_down.shd");
	ui_menuitem_e *accept = (ui_menuitem_e *)window->find_view_by_id(ACCEPT);
	if (accept)
		accept->set_item_command(0, "");  // its command would leave when it is CANCEL, too
	page_label = text_at(window, 60.0f);
	ui_view_e *head = text_at(window, 81.0f);
	if (head)
		set_label(head, "");
	for (int i = -2; i < LINES; i++) {
		ui_view_e *label = i == -2 ? page_label : i < 0 ? 0 : window->find_view_by_id(LABEL + i), *item = window->find_view_by_id(i == -2 ? PAGE : i < 0 ? HEAD : ITEM + i);
		if (label) {
			label->coords.r = LABEL_END;
			label->on_view_changed(9);
		}
		if (item) {  // the whole line is there for a finger, not only its text
			item->coords.l = ITEM_LEFT;
			item->coords.r = ITEM_END;
			item->on_view_changed(9);
			item->area = item->coords;
			item->on_view_changed(4);
		}
	}
	ui_view_e *view = window->find_view_by_id(HEAD);
	if (view) {
		view->tab = -1;
		view->on_view_changed(0x20);
		view->set_active(false);
	}
	say("");
	show_page(last_page == PAGE_TOUCH && !port_input->has_screen() ? PAGE_ACTIONS : last_page);
	if (port_input->device() == PD_PAD)
		window->set_focus(window->find_view_by_id(ITEM + last_row[page]));
}

void ui_hdl_options_controls_e::on_window_hide()
{
	remember();
	port_input->capture(false);
	ui_handler_default_e::on_window_hide();
}

void ui_hdl_options_controls_e::remember()
{
	int row = selected_line();
	last_page = page;
	last_first[page] = first;
	if (row >= 0)
		last_row[page] = row;
}

void ui_hdl_options_controls_e::show_page(int n)
{
	page = n;
	rows = page == PAGE_ACTIONS ? port_input->count() : page == PAGE_PAD ? (int)PAD_ROWS : TOUCH_ROWS + port_input->count() - 1;
	first = 0;
	scroll(last_first[page]);
}

void ui_hdl_options_controls_e::next_page(int step)
{
	int n = port_input->has_screen() ? 3 : 2;
	remember();
	say("");
	show_page((page + step + n) % n);
}

// Gives true if there was a way to go
bool ui_hdl_options_controls_e::scroll(int lines)
{
	int before = first, most = rows > LINES ? rows - LINES : 0;

	first = __max(0, __min(most, first + lines));
	update_lines();
	return first != before;
}

int ui_hdl_options_controls_e::selected_line()
{
	int id = window->selected_view ? window->selected_view->get_id() : -1;
	return id >= ITEM && id < ITEM + LINES ? id - ITEM : -1;
}

void ui_hdl_options_controls_e::say(const char *text)
{
	char str[256];
	ui_text_e *view = (ui_text_e *)window->find_view_by_id(MESSAGE);

	said_time = text[0] ? get_time() : 0;
	if (!view)
		return;
	if (asking >= 0)
		strcpy(str, "<FONT FACE=main_buttons.font XSCALE=0.75 YSCALE=0.75><CENTER>@@i_choose_trigger@@</CENTER></FONT>");  // that of the script
	else
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=0.4 YSCALE=0.4><CENTER>%s</CENTER></FONT>", text);
	view->text = str;
	view->on_view_changed(1);
	view->set_visible(asking >= 0 || text[0]);
}

// What stands in a line
void ui_hdl_options_controls_e::get_row(int row, char *title, char *value, char *right)
{
	static const char *const layouts[] = { "ORIGINAL", "MODERN", "YOUR OWN" }, *const presets[] = { "STANDARD", "SMALLER", "LARGER", "YOUR OWN" };
	static const char *const pad_titles[] = { "@@i_joystick@@", "BUTTONS", "@@i_feedback@@", "LEFT STICK DEAD ZONE", "RIGHT STICK DEAD ZONE" };
	static const char *const touch_titles[] = { "LAYOUT", "SIZE", "STRENGTH", "FOR THE LEFT HAND", "ALWAYS SHOW ALL", "PLACES" };

	right[0] = 0;
	if (page == PAGE_ACTIONS) {
		strcpy(title, port_input->action(row)->title);
		port_input->triggers(row, AK_KEYS, value, 128);
		port_input->triggers(row, AK_PAD, right, 128);
		strupr(value);
		return;
	}
	if (page == PAGE_PAD) {
		strcpy(title, pad_titles[row]);
		switch (row) {
		case ROW_PAD:
			strcpy(value, "[DISABLED]");
			if (number("i_joystick1") > 0 && number("i_joystick1") <= inp_joy_get_count()) {
				inp_joy_get_name(number("i_joystick1") + 0x142, value, 32);
				value[31] = 0;
				strupr(value);
			}
			break;
		case ROW_LAYOUT: strcpy(value, layouts[port_input->layout()]); break;
		case ROW_FEEDBACK: strcpy(value, joystick_has_force(number("i_joystick1") - 1) && number("i_feedback") ? "@@i_yes@@" : "@@i_no@@"); break;
		case ROW_DEAD: sprintf(value, "%d", number("joy_deadzone")); break;
		case ROW_DEAD2: sprintf(value, "%d", number("joy_deadzone2")); break;
		}
		return;
	}
	if (row >= TOUCH_ROWS) {
		int i = own_action(row - TOUCH_ROWS);
		strcpy(title, port_input->action(i)->title);
		strcpy(value, port_input->on_screen(i) ? "EXTRA BUTTON" : "[NO EXTRA BUTTON]");
		return;
	}
	strcpy(title, touch_titles[row]);
	switch (row) {
	case ROW_PRESET: strcpy(value, presets[port_input->touch_preset()]); break;
	case ROW_SIZE: sprintf(value, "%d", number("touch_size")); break;
	case ROW_ALPHA: sprintf(value, "%d", number("touch_alpha")); break;
	case ROW_MIRROR: strcpy(value, number("touch_mirror") ? "@@i_yes@@" : "@@i_no@@"); break;
	case ROW_ALL: strcpy(value, number("touch_all") ? "@@i_yes@@" : "@@i_no@@"); break;
	case ROW_PLACES: strcpy(value, "[MOVE THE BUTTONS]"); break;
	}
}

static void step_number(const char *name, int step, int by, int low, int high)
{
	int n = number(name) + (step ? step : 1) * by;
	set_number(name, n > high ? (step ? high : low) : n < low ? low : n);
}

// step: left or right; 0: chosen
void ui_hdl_options_controls_e::do_row(int row, int step)
{
	if (page == PAGE_ACTIONS) {
		if (!step)
			ask(row);
		return;
	}
	if (click_sound && step)
		snd_play(click_sound);
	if (page == PAGE_PAD) {
		switch (row) {
		case ROW_PAD: next_joystick(step < 0 ? -1 : 1); break;
		case ROW_LAYOUT: port_input->next_layout(step < 0 ? -1 : 1); break;
		case ROW_FEEDBACK: set_number("i_feedback", !number("i_feedback")); break;
		case ROW_DEAD: step_number("joy_deadzone", step, 5, 10, 90); break;
		case ROW_DEAD2: step_number("joy_deadzone2", step, 5, 10, 90); break;
		}
	} else if (row >= TOUCH_ROWS) {
		int i = own_action(row - TOUCH_ROWS);
		if (!port_input->put_on_screen(i, !port_input->on_screen(i)))
			say("THERE IS NO ROOM FOR MORE");
	} else {
		switch (row) {
		case ROW_PRESET: port_input->next_touch_preset(step < 0 ? -1 : 1); break;
		case ROW_SIZE: step_number("touch_size", step, 5, 60, 140); break;
		case ROW_ALPHA: step_number("touch_alpha", step, 10, 20, 100); break;
		case ROW_MIRROR: set_number("touch_mirror", !number("touch_mirror")); break;
		case ROW_ALL: set_number("touch_all", !number("touch_all")); break;
		case ROW_PLACES: port_input->edit_places(); break;
		}
	}
	update_lines();
}

void ui_hdl_options_controls_e::update_lines()
{
	static const char *const names[] = { "KEYS AND BUTTONS", "GAMEPAD", "TOUCH SCREEN" };
	char title[128], value[128], right[128];
	ui_view_e *view;

	pads = inp_joy_get_count();
	set_label(page_label, "PAGE");
	view = window->find_view_by_id(PAGE);
	if (view) {
		sprintf(right, "%d/%d", page + 1, port_input->has_screen() ? 3 : 2);
		set_line(view, names[page], right, false);
		view->set_active(asking < 0);
	}
	view = window->find_view_by_id(HEAD);
	if (view) {
		set_line(view, page == PAGE_ACTIONS ? "KEYBOARD, MOUSE" : "", page == PAGE_ACTIONS ? "GAMEPAD" : "", true);
	}
	for (int i = 0; i < LINES; i++) {
		bool there = first + i < rows;
		title[0] = value[0] = right[0] = 0;
		if (there)
			get_row(first + i, title, value, right);
		view = window->find_view_by_id(LABEL + i);
		if (view)
			set_label(view, title);
		view = window->find_view_by_id(ITEM + i);
		if (view) {
			if (view->is_visible() != there)
				view->set_visible(there);
			if (view->is_enabled() != (there && asking < 0))
				view->set_active(there && asking < 0);
			set_line(view, value, right, asking == first + i);
		}
	}
	view = window->find_view_by_id(UP);
	if (view)
		view->set_visible(first > 0 && asking < 0);
	view = window->find_view_by_id(DOWN);
	if (view)
		view->set_visible(first < rows - LINES && asking < 0);
	set_big(window->find_view_by_id(ACCEPT), asking >= 0 ? "@@i_cancel@@" : "@@i_accept@@", true);
	set_big(window->find_view_by_id(DEFAULTS), asking >= 0 ? "CLEAR" : "@@i_defaults@@", false);
}

void ui_hdl_options_controls_e::ask(int row)
{
	asking = row;
	asked_time = blink_time = get_time();
	port_input->capture(true);
	say("");
	update_lines();
}

void ui_hdl_options_controls_e::end_asking(const char *text)
{
	int row = asking;

	port_input->capture(false);
	asking = -1;
	say(text);
	update_lines();
	if (port_input->device() != PD_TOUCH)
		window->set_focus(window->find_view_by_id(ITEM + row - first));
}

void ui_hdl_options_controls_e::clear(int row, int kind)
{
	if (click_sound)
		snd_play(click_sound);
	say(port_input->clear(row, kind) ? "" : "ONE BUTTON HAS TO OPEN THE MENU");
	update_lines();
}

void ui_hdl_options_controls_e::handler()
{
	ui_handler_default_e::handler();
	if (!window || !window->is_visible())
		return;
	if (asking >= 0) {
		ui_view_e *view = window->find_view_by_id(MESSAGE);
		if (get_time() - blink_time > 0.5) {
			if (view)
				view->set_visible(!view->is_visible());
			blink_time = get_time();
		}
		int code = port_input->captured();
		if (code > 0) {
			if (click_sound)
				snd_play(click_sound);
			end_asking(port_input->bind(asking, code));
		} else if (code < 0 || get_time() - asked_time > ASK_TIME)
			end_asking("");
		return;
	}
	if (said_time && get_time() - said_time > SAY_TIME)
		say("");
	if (rows > LINES)
		port_input->list_here((float)TOP, (float)(TOP + LINES * HEIGHT), (float)HEIGHT);
	int lines = port_input->list_steps();
	if (lines && !scroll(lines))
		port_input->list_end();
	if (pads != inp_joy_get_count())
		update_lines();
}

bool ui_hdl_options_controls_e::handle_view_id_message(int id, int message, void *data, void *extra)
{
	if (id == HEAD)
		return false;
	ui_handler_default_e::handle_view_id_message(id, message, data, extra);
	if (message != 5)
		return false;
	if (asking >= 0) {
		if (id == DEFAULTS) {
			int row = asking;
			end_asking("");
			if (strcmp(port_input->action(row)->what, "escape"))
				clear(row, AK_PAD);
			clear(row, AK_KEYS);
		} else if (id == ACCEPT)
			end_asking("");
		return false;
	}
	if (id == ACCEPT)
		cmd_execute("escape");
	else if (id == UP || id == DOWN)
		scroll(id == UP ? -(LINES - 1) : LINES - 1);
	else if (id == PAGE)
		next_page(1);
	else if (id == DEFAULTS) {
		if (page == PAGE_TOUCH)
			port_input->reset_touch();
		else
			port_input->reset();
		update_lines();
	} else if (id >= ITEM && id < ITEM + LINES)
		do_row(first + id - ITEM, 0);
	return false;
}

bool ui_hdl_options_controls_e::handle_view_message(ui_view_e *view, int message, void *data, void *extra)
{
	int step = 0, line = selected_line();

	if (view != window)
		return ui_handler_default_e::handle_view_message(view, message, data, extra);
	if (asking >= 0) {  // a finger beside CLEAR and CANCEL
		float x = 0.0f, y = 0.0f;
		inp_cursor_info(&x, &y);
		if (message == 50 && y > 1.0f - 2.0f * 400.0f / 480.0f)
			end_asking("");
		return message == 10 || message == 11 || message >= 30 && message <= 32;
	}
	if (message == 10) {
		switch (*(unsigned short *)data) {
		case 0xcb: step = -1; break;
		case 0xcd: step = 1; break;
		case 0xc9: scroll(-LINES); return true;  // page up, page down, home, end
		case 0xd1: scroll(LINES); return true;
		case 0xc7: case 0xcf:
			scroll(*(unsigned short *)data == 0xc7 ? -rows : rows);
			window->set_focus(window->find_view_by_id(ITEM + (*(unsigned short *)data == 0xc7 ? 0 : __min(rows, LINES) - 1)));
			return true;
		case 0x0e: case 0xd3:  // backspace, delete
			if (line >= 0 && page == PAGE_ACTIONS)
				clear(first + line, AK_KEYS);
			return true;
		}
	} else if (message == 30) {
		int buttons = *(int *)data;
		if (buttons & 0x30) {  // the shoulder buttons
			next_page(buttons & 0x10 ? -1 : 1);
			return true;
		}
		if (buttons & 4 && line >= 0 && page == PAGE_ACTIONS) {
			clear(first + line, AK_PAD);
			return true;
		}
	} else if (message == 32)
		step = *(int *)data & 1 ? -1 : *(int *)data & 2 ? 1 : 0;
	if (step) {
		if (window->selected_view && window->selected_view->get_id() == PAGE)
			next_page(step);
		else if (line >= 0)
			do_row(first + line, step);
		return line >= 0 || message == 32;
	}
	return ui_handler_default_e::handle_view_message(view, message, data, extra);
}

// The next line and the one before, for keys and gamepads: at the edge of the list it moves, and the chosen place stays
ui_view_e *ui_hdl_options_controls_e::choose_next_tab_view(ui_view_e *view)
{
	if (view && view->get_id() == PAGE)
		scroll(-rows);
	return view && view->get_id() == ITEM + LINES - 1 && scroll(1) ? view : 0;
}

ui_view_e *ui_hdl_options_controls_e::choose_prev_tab_view(ui_view_e *view)
{
	if (view && view->get_id() == ITEM && scroll(-1))
		return view;
	if (view && view->get_id() == ACCEPT)  // round to the end of the list
		scroll(rows);
	return 0;
}

bool ui_hdl_options_controls_e::joystick_has_force(int joystick)
{
	trigger_t *trigger = joystick >= 0 ? inp_trigger(joystick + 0x143) : 0;
	return trigger && trigger->has_force;
}

void ui_hdl_options_controls_e::next_joystick(int step)
{
	int n = inp_joy_get_count() + 1, joystick = (__min(number("i_joystick1"), n - 1) + step + n) % n;

	set_number("i_joystick1", joystick);
	if (!joystick_has_force(joystick - 1))
		cvar_get("i_feedback")->set("0");
}
