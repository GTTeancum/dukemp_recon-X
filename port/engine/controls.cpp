// Actions and their triggers, for keyboard, mouse, gamepad and the controls on the screen alike: include/actions.h, docs/CONTROLS.md.
// The engine keeps the bindings as in the original. Added to it (port/overlay.json): triggers for each trigger, direction and stick of a gamepad, and
// "unbind" lines in config.cfg, without which a default that the player has taken away would be there again after the next start.
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "actions.h"
#include "port.h"
#include "controls.h"

int port_device = PD_KEYS;

class controls_t : public port_input_t {
public:
	virtual int count();
	virtual const port_action_t *action(int i);
	virtual void triggers(int i, int kind, char *text, int size);
	virtual const char *bind(int i, int code);
	virtual bool clear(int i, int kind);
	virtual void capture(bool on);
	virtual int captured();
	virtual void reset();
	virtual int layout();
	virtual void next_layout(int step);
	virtual int device() { return port_device; }
	virtual void list_here(float top, float bottom, float line);
	virtual int list_steps();
	virtual void list_end() { port_touch_list_end(); }
	virtual bool has_screen() { return port_has_touch(); }
	virtual bool on_screen(int i) { return port_touch_has(i); }
	virtual bool put_on_screen(int i, bool on) { return port_touch_put(i, on); }
	virtual int touch_preset() { return port_touch_preset(0); }
	virtual void next_touch_preset(int step) { port_touch_preset(step); }
	virtual void reset_touch() { port_touch_defaults(); }
	virtual void edit_places() { port_touch_edit(); }
};
static controls_t controls;
static const bool known = (port_input = &controls) != 0;  // for the menu, which is another module

// Triggers that the table of input.cpp has in the port only: behind those of the original
enum { TR_LT = TR_JOYSTICK + JOYSTICKS, TR_RT, TR_CROSS, TR_RIGHT_STICK = TR_CROSS + 4, TR_TOUCH = TR_RIGHT_STICK + 4 };
enum { MOST = 48 };  // actions
typedef char all_there[TR_TOUCH + MOST == TRIGGERS ? 1 : -1];
enum { TR_ESC = 1, BUTTON_BACK = 1, PADS = 24 };

static int pad_code(int i) { return i < 10 ? TR_JOY_BUTTON + i : i < 14 ? TR_JOY_LEFT + i - 10 : TR_LT + i - 14; }  // in the order of port_pad_title()
static bool is_pad(int code) { return code >= TR_JOY_BUTTON && code < TR_JOYSTICK || code >= TR_LT && code < TR_TOUCH; }
static bool is_kind(int code, int kind) { return kind == AK_PAD ? is_pad(code) : code < TR_JOY_BUTTON; }

static const port_action_t commands[] = {
	{ "escape", "MENU / BACK", false, true }, { "pause game", "PAUSE", false, false }, { "quicksave", "@@h_qsave2@@", false, false }, { "quickload", "@@h_qload2@@", false, false },
	{ "restart", "@@h_restartl2@@", false, false }, { "skip", "SKIP SCENE", false, true }, { "help", "@@i_help@@", false, true }, { "screenshot", "SCREENSHOT", false, true },
	{ "weap 0", "@@w_golden_eagle@@", false, false }, { "weap 1", "PIPEBOMB IN HAND", false, false }, { "weap 2", "@@w_shotgun@@", false, false }, { "weap 3", "@@w_arifle@@", false, false },
	{ "weap 4", "@@w_gray@@", false, false }, { "weap 5", "@@w_rlauncher@@", false, false }, { "weap 6", "@@w_pcannon@@", false, false }, { "weap 7", "X3000", false, false },
};
enum { COMMANDS = sizeof(commands) / sizeof(commands[0]) };
static port_action_t actions[MOST];
static char titles[MOST][24];
static int number;

// The impulses that input.cfg names, but for those of the free camera, which the original does not show either
int controls_t::count()
{
	static const char *const hidden[] = { "turnleft", "turnright", "pitchup", "pitchdown" };
	if (number)
		return number;
	for (int i = 0; i < IMPULSES && number < MOST - COMMANDS; i++) {
		const char *alias = inp_impulse_get(i)->alias;
		bool shown = alias[0] != 0;
		for (int k = 0; k < 4; k++)
			shown = shown && _stricmp(alias, hidden[k]);
		if (!shown)
			continue;
		v_snprintf(titles[number], sizeof(titles[number]), "@@a_%s@@", alias);
		port_action_t a = { alias, titles[number], true, false };
		actions[number++] = a;
	}
	if (!number)
		return 0;  // too early
	for (int i = 0; i < COMMANDS; i++)
		actions[number++] = commands[i];
	return number;
}

const port_action_t *controls_t::action(int i) { return i >= 0 && i < controls.count() ? &actions[i] : 0; }

int port_action_find(const char *what)
{
	for (int i = 0; i < controls.count(); i++)
		if (!_stricmp(actions[i].what, what))
			return i;
	return -1;
}

static bool does(const trigger_t *t, const port_action_t &a)
{
	return a.impulse ? t->impulse[0] && !_stricmp(t->impulse[0]->alias, a.what) : t->bind && !_stricmp(t->bind->command, a.what);
}

static bool is_skip(const trigger_t *t) { return t->bind && !_stricmp(t->bind->command, "skip"); }

static void take_impulse(trigger_t *t)
{
	if (t->impulse[0])
		t->impulse[0]->refs--;
	t->impulse[0] = 0;
}

static void take(trigger_t *t, const port_action_t &a)
{
	if (a.impulse)
		take_impulse(t);
	else
		bind_del(t->bind);
}

static void give(trigger_t *t, const char *what, bool impulse, bool always)
{
	if (impulse) {
		take_impulse(t);
		bind_add_imp(t->name, what, 0, true);
	} else
		bind_add_cmd(t->name, what, always, true);
}

static int first_of(int i, int kind)
{
	for (int code = 1; code < TRIGGERS; code++)
		if (is_kind(code, kind) && does(inp_trigger(code), actions[i]))
			return code;
	return 0;
}

// Enter, the arrows, the left mouse button and the first button of a gamepad. Directions of a gamepad reach the menus in any case.
// Left, right, up and down go with the stick and the cross at once, and up, which is also "use", may have a button beside them. So these three do not
// take a direction away from each other.
static bool needed_by_menus(int code)
{
	return code == 0x1c || code == 0x9c || code == 0xc8 || code == 0xd0 || code == 0xcb || code == 0xcd || code == TR_MOUSE_BUTTON || code == TR_JOY_BUTTON;
}

static int part_of(int code) { return code >= TR_JOY_LEFT && code <= TR_JOY_DOWN ? 1 : code >= TR_CROSS && code < TR_CROSS + 4 ? 2 : 0; }

static int direction(const port_action_t &a)
{
	static const char *const names[4] = { "left", "right", "up", "down" };
	for (int k = 0; a.impulse && k < 4; k++)
		if (!_stricmp(a.what, names[k]))
			return k;
	return -1;
}

void controls_t::triggers(int i, int kind, char *text, int size)
{
	int n = 0, k = direction(actions[i]);
	bool both = kind == AK_PAD && k >= 0 && does(inp_trigger(TR_JOY_LEFT + k), actions[i]) && does(inp_trigger(TR_CROSS + k), actions[i]);

	text[0] = 0;
	if (both)
		n = snprintf(text, size, "STICK, D-PAD");
	for (int code = 1; code < TRIGGERS && n < size - 1; code++) {
		const trigger_t *t = inp_trigger(code);
		if (t->name[0] && is_kind(code, kind) && does(t, actions[i]) && !(both && part_of(code)))
			n += snprintf(text + n, size - n, "%s%s", n ? ", " : "", t->title);
	}
}

const char *controls_t::bind(int i, int code)
{
	static char said[96];
	trigger_t *t = inp_trigger(code);
	port_action_t &a = actions[i];
	int menu = port_action_find("escape"), lost = -1, kind = is_pad(code) ? AK_PAD : AK_KEYS;

	said[0] = 0;
	if (code <= TR_ESC || code >= TRIGGERS || !t->name[0] || does(t, a))
		return said;
	bool skip = !strcmp(a.what, "skip");
	if (a.always && !skip && needed_by_menus(code))  // a command that works everywhere would take it away from them
		return "THE MENUS NEED THIS ONE";
	for (int j = 0; j < number; j++)  // to skip a film goes together with everything that is of use in the game only
		if (does(t, actions[j]) && !(skip ? actions[j].impulse : a.impulse && !strcmp(actions[j].what, "skip")))
			lost = j;
	int old = first_of(i, kind), other = 0;
	if (lost == menu && kind == AK_PAD) {  // there has to be a way into the menu: it changes places
		for (int c = code + 1; c < TRIGGERS; c++)
			if (is_pad(c) && does(inp_trigger(c), actions[menu]))
				other = c;
		if (first_of(menu, kind) != code)
			other = first_of(menu, kind);
		if (!other && (!old || needed_by_menus(old) || (inp_trigger(old)->impulse[0] && !a.impulse)))  // that one would do two things then
			return "ONE BUTTON HAS TO OPEN THE MENU";
	}
	for (int c = 1; c < TRIGGERS; c++)
		if (is_kind(c, kind) && does(inp_trigger(c), a) && !(i == menu && c == TR_ESC) && (direction(a) < 0 || part_of(c) == part_of(code)))
			take(inp_trigger(c), a);
	if (t->bind && !(is_skip(t) && a.impulse))
		bind_del(t->bind);
	if (t->impulse[0] && !skip)
		take_impulse(t);
	give(t, a.what, a.impulse, a.always);
	if (lost >= 0 && lost == menu && kind == AK_PAD && !other)
		give(inp_trigger(old), "escape", false, true);
	if (lost >= 0 && !first_of(lost, kind))
		snprintf(said, sizeof(said), "%s : NONE NOW", actions[lost].title);
	else if (lost >= 0)
		snprintf(said, sizeof(said), "%s : CHANGED", actions[lost].title);
	return said;
}

bool controls_t::clear(int i, int kind)
{
	bool menu = !strcmp(actions[i].what, "escape");

	if (menu && kind == AK_PAD)
		return false;
	for (int c = 1; c < TRIGGERS; c++)
		if (is_kind(c, kind) && does(inp_trigger(c), actions[i]) && !(menu && c == TR_ESC))
			take(inp_trigger(c), actions[i]);
	return true;
}

// Each action has a trigger that no device has, so that all goes the same way as with a key.
void port_action_press(int i, bool down)
{
	static bind_t binds[MOST];
	inp_event_t e;
	const port_action_t *a = controls.action(i);

	if (!a)
		return;
	trigger_t *t = inp_trigger(TR_TOUCH + i);
	t->scale = 1.0f;
	if (a->impulse) {
		impulse_t *imp = inp_impulse_getaliased(a->what);
		if (imp && t->impulse[0] != imp) {
			t->impulse[0] = imp;
			imp->refs++;
		}
	} else if (!t->bind) {
		v_strncpy0(binds[i].command, a->what, sizeof(binds[i].command));
		binds[i].always = a->always;
		t->bind = &binds[i];
	}
	memset(&e, 0, sizeof(e));
	e.type = down ? IE_KEY_DOWN : IE_KEY_UP;
	e.key.code = TR_TOUCH + i;
	inp_event(&e);
}

// ------------------------------------------------------------------------------------------------------------------------------------
// Layouts of a gamepad: input.cfg with what the port adds to it; one as later games have it; and the player's own, which is kept while he tries others

struct pad_bind_t { char impulse[16], command[64]; bool always; };
static pad_bind_t layouts[3][PADS];
static bool have_custom;
static bool default_impulse[TRIGGERS], default_command[TRIGGERS];

static pad_bind_t bind_of(int code)
{
	pad_bind_t b;
	const trigger_t *t = inp_trigger(code);
	memset(&b, 0, sizeof(b));
	if (t->impulse[0])
		v_strncpy0(b.impulse, t->impulse[0]->alias, sizeof(b.impulse));
	if (t->bind) {
		v_strncpy0(b.command, t->bind->command, sizeof(b.command));
		b.always = t->bind->always;
	}
	return b;
}

static void set_bind(int code, const pad_bind_t &b)
{
	trigger_t *t = inp_trigger(code);
	if (t->bind)
		bind_del(t->bind);
	take_impulse(t);
	if (b.impulse[0])
		give(t, b.impulse, true, false);
	if (b.command[0])
		give(t, b.command, false, b.always);
}

static void make_modern()
{
	static const struct { const char *trigger, *impulse, *command; } modern[] = {
		{ "js_b1", "jump", "skip" }, { "js_b2", "kick", 0 }, { "js_b3", "attack", 0 }, { "js_b4", "pipebomb", 0 }, { "js_b5", "prev", 0 }, { "js_b6", "next", 0 },
		{ "js_b7", 0, "quicksave" }, { "js_b8", 0, "escape" }, { "js_b9", "zoom", 0 }, { "js_b10", 0, "quickload" }, { "js_lt", "look", 0 }, { "js_rt", "attack", 0 },
		{ "js_left", "left", 0 }, { "js_right", "right", 0 }, { "js_up", "up", 0 }, { "js_down", "down", 0 },
		{ "js_dleft", "left", 0 }, { "js_dright", "right", 0 }, { "js_dup", "up", 0 }, { "js_ddown", "down", 0 },
	};
	memset(layouts[PL_MODERN], 0, sizeof(layouts[PL_MODERN]));
	for (size_t i = 0; i < sizeof(modern) / sizeof(modern[0]); i++)
		for (int k = 0; k < PADS; k++)
			if (!strcmp(inp_trigger(pad_code(k))->name, modern[i].trigger)) {
				pad_bind_t &b = layouts[PL_MODERN][k];
				v_strncpy0(b.impulse, modern[i].impulse ? modern[i].impulse : "", sizeof(b.impulse));
				v_strncpy0(b.command, modern[i].command ? modern[i].command : "", sizeof(b.command));
				b.always = !strcmp(b.command, "escape") || !strcmp(b.command, "skip");
			}
}

int controls_t::layout()
{
	for (int n = 0; n < PL_CUSTOM; n++) {
		bool same = true;
		for (int k = 0; k < PADS && same; k++) {
			pad_bind_t b = bind_of(pad_code(k));
			same = !_stricmp(b.impulse, layouts[n][k].impulse) && !_stricmp(b.command, layouts[n][k].command);
		}
		if (same)
			return n;
	}
	return PL_CUSTOM;
}

void controls_t::next_layout(int step)
{
	int now = layout(), n = have_custom || now == PL_CUSTOM ? 3 : 2, k;

	if (now == PL_CUSTOM) {
		have_custom = true;
		for (k = 0; k < PADS; k++)
			layouts[PL_CUSTOM][k] = bind_of(pad_code(k));
	}
	now = (now + step + n) % n;
	for (k = 0; k < PADS; k++)
		set_bind(pad_code(k), layouts[now][k]);
}

static void add_impulse(const char *trigger, const char *alias) { give(inp_trigger_name(trigger), alias, true, false); }
static void add_command(const char *trigger, const char *command, bool always)
{
	trigger_t *t = inp_trigger_name(trigger);
	if (!t->bind)
		give(t, command, false, always);
}

// After input.cfg, at the start and when the player wants the defaults back. In the original Start is the weapon after, and nothing on a gamepad opens the
// menu. Now Start does, and the two triggers, which could not be told apart, have the weapons.
static void defaults()
{
	static const char *const ways[4] = { "left", "right", "up", "down" };
	trigger_t *start = inp_trigger(TR_JOY_BUTTON + 7), *back = inp_trigger(TR_JOY_BUTTON + 6);

	add_command("pause", "pause game", false);
	add_command("space", "skip", true);
	if (start->impulse[0] && !_stricmp(start->impulse[0]->alias, "next"))
		take_impulse(start);
	if (!start->impulse[0])
		add_command("js_b8", "escape", true);
	add_command("js_b1", "skip", true);
	add_command("js_b9", "quickload", false);
	add_command("js_b10", "quicksave", false);
#ifdef __vita__
	if (back->impulse[0] && !_stricmp(back->impulse[0]->alias, "prev"))
		add_impulse("js_b7", "next");  // it has no second pair of triggers, and with one button for weapons it has to be this one
#endif
	(void)back;
	add_impulse("js_lt", "prev");
	add_impulse("js_rt", "next");
	for (int k = 0; k < 4; k++)
		if (inp_trigger(TR_JOY_LEFT + k)->impulse[0])
			give(inp_trigger(TR_CROSS + k), inp_trigger(TR_JOY_LEFT + k)->impulse[0]->alias, true, false);
		else
			give(inp_trigger(TR_CROSS + k), ways[k], true, false);
	for (int code = 0; code < TRIGGERS; code++) {
		default_impulse[code] = inp_trigger(code)->impulse[0] != 0;
		default_command[code] = inp_trigger(code)->bind != 0;
	}
	for (int k = 0; k < PADS; k++)
		layouts[PL_ORIGINAL][k] = bind_of(pad_code(k));
	make_modern();
}

static cvar_t version = { "port_controls", "1", 0, 0, true };  // config.cfg has it when it was written by a version with these actions
static cvar_t stick_dead = { "joy_deadzone", "50", 0, 0, true };          // percent of the way, where a direction begins to count; as in the original
static cvar_t right_stick_dead = { "joy_deadzone2", "50", 0, 0, true };

// After config.cfg, or when there is none yet
static void loaded()
{
	static bool done;
	trigger_t *start = inp_trigger(TR_JOY_BUTTON + 7), *right = inp_trigger(TR_RT);

	if (done)
		return;
	done = true;
	if (!cvar_get("port_controls")) {  // of an older version: Start or the right trigger was this button, the cross was the stick
		if (start->impulse[0]) {
			give(right, start->impulse[0]->alias, true, false);
			take_impulse(start);
			if (!start->bind)
				give(start, "escape", false, true);
		}
		if (inp_trigger(TR_JOY_BUTTON + 6)->impulse[0])
			give(inp_trigger(TR_LT), inp_trigger(TR_JOY_BUTTON + 6)->impulse[0]->alias, true, false);
		for (int k = 0; k < 4; k++)
			if (inp_trigger(TR_JOY_LEFT + k)->impulse[0])
				give(inp_trigger(TR_CROSS + k), inp_trigger(TR_JOY_LEFT + k)->impulse[0]->alias, true, false);
	}
	cvar_register_variable(&version, false);
	cvar_register_variable(&stick_dead, false);
	cvar_register_variable(&right_stick_dead, false);
	int menu = port_action_find("escape");
	if (menu >= 0 && !first_of(menu, AK_PAD)) {  // somebody has changed the file by hand
		static const int order[] = { 7, 6, 9, 8 };
		int free = 7;
		for (int k = 3; k >= 0; k--) {
			const trigger_t *t = inp_trigger(TR_JOY_BUTTON + order[k]);
			if (!t->bind && !t->impulse[0])
				free = order[k];
		}
		take_impulse(inp_trigger(TR_JOY_BUTTON + free));
		give(inp_trigger(TR_JOY_BUTTON + free), "escape", false, true);
	}
	if (menu >= 0 && !does(inp_trigger(TR_ESC), actions[menu]))
		give(inp_trigger(TR_ESC), "escape", false, true);
}

// commands.cpp has done a file, or there is none with this name
void port_executed(const char *name)
{
	if (!_stricmp(name, "input.cfg"))
		defaults();
	else if (!_stricmp(name, "config.cfg"))
		loaded();
}

void controls_t::reset()
{
	for (int code = 0; code < TR_TOUCH; code++) {
		trigger_t *t = inp_trigger(code);
		bool ours = false;
		for (int i = 0; i < count(); i++)
			ours = ours || (t->bind && !actions[i].impulse && does(t, actions[i]));
		if (ours)
			bind_del(t->bind);
		take_impulse(t);
	}
	cmd_execute("exec input.cfg");
	stick_dead.set(stick_dead.def_text);
	right_stick_dead.set(right_stick_dead.def_text);
}

// For config.cfg: what input.cfg will bind again although it is gone
int port_unbound(int code, char *line, int size)
{
	const trigger_t *t = inp_trigger(code);
	int n = 0;

	line[0] = 0;
	if (default_command[code] && !t->bind)
		n = v_snprintf(line, size, "unbind_cmd %s\r\n", t->name);
	if (default_impulse[code] && !t->impulse[0])
		n += v_snprintf(line + n, size - n, "unbind_imp %s\r\n", t->name);
	return n;
}

// ------------------------------------------------------------------------------------------------------------------------------------
// The next trigger for the menu

static struct { bool on; int code, up; } next;

void controls_t::capture(bool on)
{
	next.on = on;
	next.code = 0;
}

int controls_t::captured() { return next.code; }

static bool caught(int code)
{
	if (!next.on)
		return false;
	if (!next.code)
		next.code = code;
	return true;
}

bool port_capture_end() { return caught(-1); }

// Called by window.cpp for keys, buttons and the wheel; true: nobody else gets the event. Fingers do not come here (touch.cpp makes them a pointer), and the lowest part of the window has buttons
bool port_capture_event(const port_event_t &p)
{
	float x, y;

	if ((p.type == PE_KEY_UP || p.type == PE_BUTTON_UP) && next.up && next.up == (p.type == PE_KEY_UP ? p.code : TR_MOUSE_BUTTON + p.code)) {
		next.up = 0;
		return true;
	}
	if (!next.on)
		return false;
	switch (p.type) {
	case PE_KEY_DOWN:
		if (p.repeat)
			return true;
		next.up = p.code;
		return caught(p.code == TR_ESC ? -1 : p.code);
	case PE_BUTTON_DOWN:
		inp_cursor_info(&x, &y);
		if (y < 1.0f - 2.0f * 400.0f / 480.0f)
			return false;
		next.up = TR_MOUSE_BUTTON + p.code;
		return caught(TR_MOUSE_BUTTON + p.code);
	case PE_WHEEL:
		return caught(p.code > 0 ? TR_WHEEL_UP : TR_WHEEL_DOWN);
	default:
		return false;
	}
}

// ------------------------------------------------------------------------------------------------------------------------------------
// The gamepad of process_events (input.cpp)

static struct { bool left, right, up, down; } way;  // for the menus: stick and cross alike
static unsigned int way_time;

static void hold(int code, bool on)
{
	trigger_t *t = inp_trigger(code);

	if (on == t->down)
		return;
	if (on) {
		port_device = PD_PAD;
		t->handled = caught(code);  // then it does nothing until it is let go
		t->down = true;
	} else {
		t->down = false;
		t->amount = 0;
		t->handled = false;
	}
}

// It begins to count at the dead zone, and stops a little before it, so that a stick that stands there does not flicker.
static bool beyond(float v, float zone, int code) { return v > (inp_trigger(code)->down ? 0.85f * zone : zone); }

static float zone(cvar_t *v)
{
	int n = v_atoi(v->get_string());
	return (n < 10 ? 10 : n > 90 ? 90 : n) * 0.01f;
}

static void stick(int first, float x, float y, float dead)
{
	hold(first, beyond(-x, dead, first));
	hold(first + 1, beyond(x, dead, first + 1));
	hold(first + 2, beyond(-y, dead, first + 2));
	hold(first + 3, beyond(y, dead, first + 3));
}

// All that is no button, or IE_PAD_AGAIN. Gives true when *m is a message for the menus.
bool port_pad_moved(const inp_event_t *e, inp_message_t *m)
{
	const float all = 65535.0f;
	bool moved = e->type == IE_JOY_MOVE;

	memset(m, 0, sizeof(*m));
	m->type = IM_JOY;
	if (moved) {
		int pov = e->joy.pov == 10 ? -1 : e->joy.pov;
		bool before[4] = { way.left, way.right, way.up, way.down };
		stick(TR_JOY_LEFT, e->joy.x / all, e->joy.y / all, zone(&stick_dead));
		stick(TR_RIGHT_STICK, e->joy.rx / all, e->joy.ry / all, zone(&right_stick_dead));
		hold(TR_LT, beyond(e->joy.slider[0] / all, 0.4f, TR_LT));
		hold(TR_RT, beyond(e->joy.slider[1] / all, 0.4f, TR_RT));
		hold(TR_CROSS, pov > 18000);
		hold(TR_CROSS + 1, pov > 0 && pov < 18000);
		hold(TR_CROSS + 2, pov >= 0 && pov < 9000 || pov > 27000);
		hold(TR_CROSS + 3, pov > 9000 && pov < 27000);
		way.left = inp_trigger(TR_JOY_LEFT)->down || inp_trigger(TR_CROSS)->down;
		way.right = inp_trigger(TR_JOY_LEFT + 1)->down || inp_trigger(TR_CROSS + 1)->down;
		way.up = inp_trigger(TR_JOY_LEFT + 2)->down || inp_trigger(TR_CROSS + 2)->down;
		way.down = inp_trigger(TR_JOY_LEFT + 3)->down || inp_trigger(TR_CROSS + 3)->down;
		if (before[0] != way.left || before[1] != way.right || before[2] != way.up || before[3] != way.down)
			way_time = port_ms() + 400;
	}
	if (next.on)
		return false;
	if (moved || e->joy.unk_4) {
		m->joy.left = way.left;
		m->joy.right = way.right;
		m->joy.up = way.up;
		m->joy.down = way.down;
	}
	return true;
}

// A button of the gamepad. True: it goes nowhere else. In menus the second one goes back, whatever it does in the game.
bool port_pad_button(trigger_t *t, bool down)
{
	int code = t - inp_trigger(0);

	if (!down)
		return !t->down;
	port_device = PD_PAD;
	if (caught(code))
		return true;
	if (code == TR_JOY_BUTTON + BUTTON_BACK && !inp_game_keys) {
		cmd_execute("escape");
		return true;
	}
	return false;
}

// What opens and leaves menus is no answer in them.
bool port_pad_tells(const trigger_t *t) { return !(t->bind && t->bind->always && !is_skip(t)); }

// The key that skips films is an ordinary one everywhere else.
bool port_key_tells(const trigger_t *t) { return is_skip(t); }

// ------------------------------------------------------------------------------------------------------------------------------------

static struct { unsigned int frame; float top, bottom, line; int steps; } list;
static unsigned int frames;

void controls_t::list_here(float top, float bottom, float line)
{
	list.frame = frames;
	list.top = 1.0f - top / 240.0f;
	list.bottom = 1.0f - bottom / 240.0f;
	list.line = line / 240.0f;
}

int controls_t::list_steps()
{
	int n = list.steps;
	list.steps = 0;
	return n;
}

bool port_list_shown() { return !inp_game_keys && list.line > 0.0f && frames - list.frame < 3; }
bool port_list_at(float x, float y) { return port_list_shown() && x > -1.0f && x < 1.0f && y < list.top && y > list.bottom; }
float port_list_line() { return list.line; }
void port_list_move(int lines) { list.steps += lines; }

// Once in a frame, from window.cpp
void port_controls_frame()
{
	static int pads = -1, chosen = -1;
	static cvar_t *wanted;
	if (!wanted)
		wanted = cvar_get("i_joystick1");  // looks through all of them
	int now = port_pads_count(), joystick = v_atoi(wanted ? wanted->get_string() : "1");

	frames++;
	if (pads < 0)
		port_device = port_touch_first() ? PD_TOUCH : PD_KEYS;
	if (now != pads || joystick != chosen) {
		for (int i = 10; i < PADS; i++)
			hold(pad_code(i), false);
		if (pads >= 0 || now)
			port_device = now > pads ? PD_PAD : port_device == PD_PAD ? (port_touch_first() ? PD_TOUCH : PD_KEYS) : port_device;
		pads = now;
		chosen = joystick;
		for (int i = 0; i < PADS; i++)
			port_pad_title(joystick - 1, i, inp_trigger(pad_code(i))->title, sizeof(inp_trigger(0)->title));
	}
	if (!inp_game_keys && (way.left || way.right || way.up || way.down) && (int)(port_ms() - way_time) >= 0) {
		inp_event_t e;
		way_time = port_ms() + 90;
		memset(&e, 0, sizeof(e));
		e.type = IE_PAD_AGAIN;
		inp_event(&e);     // let go
		e.joy.unk_4 = 1;   // and there again
		inp_event(&e);
	}
}
