// Fingers. In menus and dialogs, where the bindings of the game are off (inp_game_keys), a finger is the pointer with its left button.
// In the game it works the controls on the screen, of which only those are there that do something now (port_situation, docs/TOUCH.md). A control
// does one of the actions that keys and gamepads have, too (controls.cpp). Beside them the player can have buttons of his own, for any action.
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "prism3d/rend.h"
#include "port.h"
#include "controls.h"

void port_handle(const port_event_t &e);  // window.cpp

enum { LEFT, RIGHT, UP, DOWN, JUMP, ATTACK, KICK, PIPEBOMB, LOOK, PREV, NEXT, KEYS };
static const char *const impulse_names[KEYS] = { "left", "right", "up", "down", "jump", "attack", "kick", "pipebomb", "look", "prev", "next" };
static bool pressed[KEYS];
bool port_touch_draw;                     // tests: the controls are drawn also when they do not work

// The pictures of the controls, as lines
#define LINES(a) a, sizeof(a) / sizeof(a[0])
struct picture_t { const float (*lines)[4]; int count; };
static const float pad_lines[][4] = {
	{ -0.55f, 0.18f, -0.75f, 0, }, { -0.75f, 0, -0.55f, -0.18f }, { 0.55f, 0.18f, 0.75f, 0 }, { 0.75f, 0, 0.55f, -0.18f },
	{ -0.18f, 0.55f, 0, 0.75f }, { 0, 0.75f, 0.18f, 0.55f }, { -0.18f, -0.55f, 0, -0.75f }, { 0, -0.75f, 0.18f, -0.55f },
};
static const float jump_lines[][4] = { { 0, -0.3f, 0, 0.55f }, { 0, 0.55f, -0.35f, 0.2f }, { 0, 0.55f, 0.35f, 0.2f }, { -0.4f, -0.5f, 0.4f, -0.5f } };
static const float drop_lines[][4] = {  // the jetpack, and an arrow away from it
	{ -0.45f, 0.55f, -0.45f, 0 }, { -0.45f, 0, -0.15f, 0 }, { -0.15f, 0, -0.15f, 0.55f }, { -0.15f, 0.55f, -0.45f, 0.55f },
	{ 0.45f, 0.55f, 0.45f, 0 }, { 0.45f, 0, 0.15f, 0 }, { 0.15f, 0, 0.15f, 0.55f }, { 0.15f, 0.55f, 0.45f, 0.55f }, { -0.15f, 0.3f, 0.15f, 0.3f },
	{ 0, -0.15f, 0, -0.65f }, { -0.2f, -0.45f, 0, -0.65f }, { 0.2f, -0.45f, 0, -0.65f },
};
static const float attack_lines[][4] = { { -0.6f, 0, -0.2f, 0 }, { 0.2f, 0, 0.6f, 0 }, { 0, 0.2f, 0, 0.6f }, { 0, -0.6f, 0, -0.2f } };
static const float kick_lines[][4] = {  // a boot
	{ -0.35f, 0.5f, -0.35f, -0.45f }, { -0.35f, -0.45f, 0.5f, -0.45f }, { 0.5f, -0.45f, 0.4f, -0.15f }, { 0.4f, -0.15f, 0.05f, -0.05f }, { 0.05f, -0.05f, 0.05f, 0.5f },
	{ 0.05f, 0.5f, -0.35f, 0.5f },
};
static const float hand_lines[][4] = {
	{ -0.15f, -0.1f, -0.15f, 0.6f }, { -0.15f, 0.6f, 0.05f, 0.6f }, { 0.05f, 0.6f, 0.05f, 0.1f }, { 0.05f, 0.1f, 0.45f, 0 }, { 0.45f, 0, 0.35f, -0.55f },
	{ 0.35f, -0.55f, -0.2f, -0.55f }, { -0.2f, -0.55f, -0.5f, -0.05f }, { -0.5f, -0.05f, -0.35f, 0.05f }, { -0.35f, 0.05f, -0.15f, -0.15f },
};
static const float way_lines[][4] = {  // a door, and an arrow into it
	{ -0.1f, 0.55f, 0.45f, 0.55f }, { 0.45f, 0.55f, 0.45f, -0.55f }, { 0.45f, -0.55f, -0.1f, -0.55f }, { -0.6f, 0, 0.2f, 0 }, { 0.2f, 0, 0, 0.2f }, { 0.2f, 0, 0, -0.2f },
};
static const float ladder_up_lines[][4] = {
	{ -0.5f, 0.6f, -0.5f, -0.6f }, { -0.05f, 0.6f, -0.05f, -0.6f }, { -0.5f, 0.35f, -0.05f, 0.35f }, { -0.5f, 0, -0.05f, 0 }, { -0.5f, -0.35f, -0.05f, -0.35f },
	{ 0.4f, -0.4f, 0.4f, 0.4f }, { 0.4f, 0.4f, 0.2f, 0.2f }, { 0.4f, 0.4f, 0.6f, 0.2f },
};
static const float ladder_down_lines[][4] = {
	{ -0.5f, 0.6f, -0.5f, -0.6f }, { -0.05f, 0.6f, -0.05f, -0.6f }, { -0.5f, 0.35f, -0.05f, 0.35f }, { -0.5f, 0, -0.05f, 0 }, { -0.5f, -0.35f, -0.05f, -0.35f },
	{ 0.4f, -0.4f, 0.4f, 0.4f }, { 0.4f, -0.4f, 0.2f, -0.2f }, { 0.4f, -0.4f, 0.6f, -0.2f },
};
static const float bomb_lines[][4] = {
	{ -0.55f, -0.35f, 0.3f, -0.35f }, { 0.3f, -0.35f, 0.3f, 0.1f }, { 0.3f, 0.1f, -0.55f, 0.1f }, { -0.55f, 0.1f, -0.55f, -0.35f }, { 0.3f, -0.12f, 0.5f, 0.1f }, { 0.5f, 0.1f, 0.45f, 0.45f },
};
static const float look_lines[][4] = {  // an eye
	{ -0.6f, 0, 0, 0.35f }, { 0, 0.35f, 0.6f, 0 }, { 0.6f, 0, 0, -0.35f }, { 0, -0.35f, -0.6f, 0 }, { 0, 0.05f, 0, -0.05f },
};
static const float skip_lines[][4] = { { -0.45f, 0.4f, -0.05f, 0 }, { -0.05f, 0, -0.45f, -0.4f }, { 0, 0.4f, 0.4f, 0 }, { 0.4f, 0, 0, -0.4f }, { 0.5f, 0.4f, 0.5f, -0.4f } };
static const float go_lines[][4] = { { -0.15f, 0.4f, 0.3f, 0 }, { 0.3f, 0, -0.15f, -0.4f } };
static const float left_lines[][4] = { { 0.5f, 0, -0.5f, 0 }, { -0.5f, 0, -0.15f, 0.35f }, { -0.5f, 0, -0.15f, -0.35f } };
static const float right_lines[][4] = { { -0.5f, 0, 0.5f, 0 }, { 0.5f, 0, 0.15f, 0.35f }, { 0.5f, 0, 0.15f, -0.35f } };
static const float up_lines[][4] = { { 0, -0.5f, 0, 0.5f }, { 0, 0.5f, 0.35f, 0.15f }, { 0, 0.5f, -0.35f, 0.15f } };
static const float down_lines[][4] = { { 0, 0.5f, 0, -0.5f }, { 0, -0.5f, 0.35f, -0.15f }, { 0, -0.5f, -0.35f, -0.15f } };
static const float zoom_lines[][4] = {  // a magnifying glass
	{ -0.15f, 0.55f, 0.2f, 0.4f }, { 0.2f, 0.4f, 0.3f, 0.1f }, { 0.3f, 0.1f, 0.15f, -0.2f }, { 0.15f, -0.2f, -0.15f, -0.35f }, { -0.15f, -0.35f, -0.5f, -0.2f }, { -0.5f, -0.2f, -0.6f, 0.1f },
	{ -0.6f, 0.1f, -0.5f, 0.4f }, { -0.5f, 0.4f, -0.15f, 0.55f }, { 0.18f, -0.2f, 0.55f, -0.6f },
};
static const float prev_lines[][4] = { { 0.1f, 0.4f, -0.3f, 0 }, { -0.3f, 0, 0.1f, -0.4f }, { 0.5f, 0.4f, 0.1f, 0 }, { 0.1f, 0, 0.5f, -0.4f } };
static const float next_lines[][4] = { { -0.1f, 0.4f, 0.3f, 0 }, { 0.3f, 0, -0.1f, -0.4f }, { -0.5f, 0.4f, -0.1f, 0 }, { -0.1f, 0, -0.5f, -0.4f } };
static const float pause_lines[][4] = { { -0.22f, 0.45f, -0.22f, -0.45f }, { 0.22f, 0.45f, 0.22f, -0.45f } };
static const float save_lines[][4] = {  // an arrow into a tray, and out of it
	{ 0, 0.6f, 0, -0.1f }, { 0, -0.1f, 0.25f, 0.15f }, { 0, -0.1f, -0.25f, 0.15f }, { -0.55f, 0, -0.55f, -0.45f }, { -0.55f, -0.45f, 0.55f, -0.45f }, { 0.55f, -0.45f, 0.55f, 0 },
};
static const float load_lines[][4] = {
	{ 0, 0.6f, 0, -0.15f }, { 0, 0.6f, 0.25f, 0.35f }, { 0, 0.6f, -0.25f, 0.35f }, { -0.55f, 0, -0.55f, -0.45f }, { -0.55f, -0.45f, 0.55f, -0.45f }, { 0.55f, -0.45f, 0.55f, 0 },
};
static const float help_lines[][4] = {
	{ -0.3f, 0.3f, -0.15f, 0.55f }, { -0.15f, 0.55f, 0.15f, 0.55f }, { 0.15f, 0.55f, 0.3f, 0.3f }, { 0.3f, 0.3f, 0.2f, 0.1f }, { 0.2f, 0.1f, 0, -0.05f }, { 0, -0.05f, 0, -0.25f }, { 0, -0.5f, 0, -0.55f },
};
static const float camera_lines[][4] = {
	{ -0.6f, 0.3f, -0.6f, -0.4f }, { -0.6f, -0.4f, 0.6f, -0.4f }, { 0.6f, -0.4f, 0.6f, 0.3f }, { 0.6f, 0.3f, 0.3f, 0.3f }, { 0.3f, 0.3f, 0.2f, 0.5f }, { 0.2f, 0.5f, -0.2f, 0.5f }, { -0.2f, 0.5f, -0.3f, 0.3f },
	{ -0.3f, 0.3f, -0.6f, 0.3f }, { 0, 0.15f, 0.2f, -0.05f }, { 0.2f, -0.05f, 0, -0.25f }, { 0, -0.25f, -0.2f, -0.05f }, { -0.2f, -0.05f, 0, 0.15f },
};
static const float menu_lines[][4] = { { -0.4f, 0.3f, 0.4f, 0.3f }, { -0.4f, 0, 0.4f, 0 }, { -0.4f, -0.3f, 0.4f, -0.3f } };
static const float pistol_lines[][4] = {
	{ -0.55f, 0.3f, 0.6f, 0.3f }, { 0.6f, 0.3f, 0.6f, 0.08f }, { 0.6f, 0.08f, -0.15f, 0.08f }, { -0.55f, 0.3f, -0.5f, 0 }, { -0.5f, 0, -0.6f, -0.45f }, { -0.6f, -0.45f, -0.28f, -0.45f },
	{ -0.28f, -0.45f, -0.15f, 0.08f }, { -0.2f, -0.12f, 0.05f, -0.12f }, { 0.05f, -0.12f, 0.08f, 0.08f },
};
static const float shotgun_lines[][4] = {
	{ -0.25f, 0.18f, 0.7f, 0.18f }, { -0.25f, 0.02f, 0.7f, 0.02f }, { 0.7f, 0.18f, 0.7f, 0.02f }, { 0.15f, -0.1f, 0.5f, -0.1f }, { -0.25f, 0.18f, -0.7f, 0 }, { -0.7f, 0, -0.7f, -0.25f },
	{ -0.7f, -0.25f, -0.25f, 0.02f },
};
static const float rifle_lines[][4] = {
	{ -0.3f, 0.22f, 0.3f, 0.22f }, { 0.3f, 0.22f, 0.3f, 0 }, { 0.3f, 0, -0.3f, 0 }, { 0.3f, 0.12f, 0.75f, 0.12f }, { -0.3f, 0.18f, -0.7f, 0.12f }, { -0.7f, 0.12f, -0.7f, -0.15f },
	{ -0.7f, -0.15f, -0.3f, 0 }, { 0, 0, 0.1f, -0.42f }, { 0.1f, -0.42f, 0.28f, -0.38f }, { 0.28f, -0.38f, 0.18f, 0 }, { -0.2f, 0, -0.3f, -0.32f },
};
static const float glopp_lines[][4] = {
	{ -0.55f, 0.12f, 0.2f, 0.12f }, { -0.55f, -0.12f, 0.2f, -0.12f }, { -0.55f, 0.12f, -0.55f, -0.12f }, { 0.2f, 0.12f, 0.6f, 0.28f }, { 0.2f, -0.12f, 0.6f, -0.28f }, { 0.6f, 0.28f, 0.6f, -0.28f },
	{ -0.4f, 0.12f, -0.3f, 0.42f }, { -0.3f, 0.42f, -0.05f, 0.42f }, { -0.05f, 0.42f, 0.05f, 0.12f }, { -0.35f, -0.12f, -0.42f, -0.48f },
};
static const float rocket_lines[][4] = {
	{ -0.7f, 0.25f, 0.35f, 0.25f }, { -0.7f, 0, 0.35f, 0 }, { -0.7f, 0.25f, -0.7f, 0 }, { 0.35f, 0.32f, 0.35f, -0.07f }, { 0.35f, 0.32f, 0.72f, 0.12f }, { 0.72f, 0.12f, 0.35f, -0.07f },
	{ -0.2f, 0, -0.26f, -0.38f }, { 0.12f, 0, 0.12f, -0.25f },
};
static const float pulse_lines[][4] = {
	{ -0.6f, 0.25f, 0.65f, 0.25f }, { -0.6f, -0.15f, 0.65f, -0.15f }, { -0.6f, 0.25f, -0.6f, -0.15f }, { 0.05f, 0.25f, 0.05f, -0.15f }, { 0.2f, 0.05f, 0.35f, 0.13f }, { 0.35f, 0.13f, 0.45f, -0.03f },
	{ 0.45f, -0.03f, 0.65f, 0.05f }, { -0.35f, -0.15f, -0.42f, -0.5f },
};
static const float x_lines[][4] = { { -0.4f, 0.4f, 0.4f, -0.4f }, { -0.4f, -0.4f, 0.4f, 0.4f }, { -0.6f, 0, -0.35f, 0 }, { 0.6f, 0, 0.35f, 0 }, { 0, 0.6f, 0, 0.35f }, { 0, -0.6f, 0, -0.35f } };
static const float places_lines[][4] = {  // three sliders
	{ -0.5f, 0.35f, 0.5f, 0.35f }, { -0.2f, 0.5f, -0.2f, 0.2f }, { -0.5f, 0, 0.5f, 0 }, { 0.25f, 0.15f, 0.25f, -0.15f }, { -0.5f, -0.35f, 0.5f, -0.35f }, { -0.05f, -0.2f, -0.05f, -0.5f },
};
static const float small_lines[][4] = { { -0.2f, 0.2f, 0.2f, 0.2f }, { 0.2f, 0.2f, 0.2f, -0.2f }, { 0.2f, -0.2f, -0.2f, -0.2f }, { -0.2f, -0.2f, -0.2f, 0.2f } };
static const float big_lines[][4] = { { -0.5f, 0.5f, 0.5f, 0.5f }, { 0.5f, 0.5f, 0.5f, -0.5f }, { 0.5f, -0.5f, -0.5f, -0.5f }, { -0.5f, -0.5f, -0.5f, 0.5f } };
static const float glass_lines[][4] = { { 0, 0.6f, 0.4f, -0.1f }, { 0.4f, -0.1f, 0.25f, -0.5f }, { 0.25f, -0.5f, -0.25f, -0.5f }, { -0.25f, -0.5f, -0.4f, -0.1f }, { -0.4f, -0.1f, 0, 0.6f } };  // a drop
static const float mirror_lines[][4] = {
	{ -0.6f, 0.2f, 0.6f, 0.2f }, { 0.6f, 0.2f, 0.4f, 0.4f }, { 0.6f, 0.2f, 0.4f, 0 }, { -0.6f, -0.25f, 0.6f, -0.25f }, { -0.6f, -0.25f, -0.4f, -0.05f }, { -0.6f, -0.25f, -0.4f, -0.45f },
};
#define DOT(x, y) { x - 0.03f, y, x + 0.03f, y }
static const float all_lines[][4] = { DOT(-0.4f, 0.4f), DOT(0, 0.4f), DOT(0.4f, 0.4f), DOT(-0.4f, 0), DOT(0, 0), DOT(0.4f, 0), DOT(-0.4f, -0.4f), DOT(0, -0.4f), DOT(0.4f, -0.4f) };
static const float reset_lines[][4] = {
	{ -0.45f, 0.25f, -0.1f, 0.5f }, { -0.1f, 0.5f, 0.35f, 0.35f }, { 0.35f, 0.35f, 0.5f, -0.05f }, { 0.5f, -0.05f, 0.25f, -0.45f }, { 0.25f, -0.45f, -0.25f, -0.45f }, { -0.25f, -0.45f, -0.45f, -0.2f },
	{ -0.45f, 0.25f, -0.5f, 0.6f }, { -0.45f, 0.25f, -0.12f, 0.15f },
};
static const float add_lines[][4] = { { -0.5f, 0, 0.5f, 0 }, { 0, 0.5f, 0, -0.5f } };
static const float change_lines[][4] = {  // from one to the other
	{ -0.6f, 0.45f, -0.2f, 0.45f }, { -0.2f, 0.45f, -0.2f, 0.05f }, { -0.2f, 0.05f, -0.6f, 0.05f }, { -0.6f, 0.05f, -0.6f, 0.45f }, { 0.6f, -0.45f, 0.2f, -0.45f }, { 0.2f, -0.45f, 0.2f, -0.05f },
	{ 0.2f, -0.05f, 0.6f, -0.05f }, { 0.6f, -0.05f, 0.6f, -0.45f }, { 0, 0.25f, 0.4f, 0.25f }, { 0.4f, 0.25f, 0.4f, 0.1f },
};
static const float remove_lines[][4] = {  // a bin
	{ -0.5f, 0.35f, 0.5f, 0.35f }, { -0.15f, 0.35f, -0.15f, 0.55f }, { -0.15f, 0.55f, 0.15f, 0.55f }, { 0.15f, 0.55f, 0.15f, 0.35f }, { -0.38f, 0.35f, -0.28f, -0.55f }, { -0.28f, -0.55f, 0.28f, -0.55f },
	{ 0.28f, -0.55f, 0.38f, 0.35f },
};
static const float done_lines[][4] = { { -0.5f, 0, -0.15f, -0.4f }, { -0.15f, -0.4f, 0.5f, 0.4f } };

static const picture_t weapon_pictures[8] = {
	{ LINES(pistol_lines) }, { LINES(bomb_lines) }, { LINES(shotgun_lines) }, { LINES(rifle_lines) }, { LINES(glopp_lines) }, { LINES(rocket_lines) }, { LINES(pulse_lines) }, { LINES(x_lines) },
};
// Of the actions, for buttons of the player's own and for the list at the button for the menu
static const struct { const char *what; picture_t picture; } action_pictures[] = {
	{ "left", { LINES(left_lines) } }, { "right", { LINES(right_lines) } }, { "up", { LINES(up_lines) } }, { "down", { LINES(down_lines) } }, { "jump", { LINES(jump_lines) } }, { "attack", { LINES(attack_lines) } },
	{ "kick", { LINES(kick_lines) } }, { "pipebomb", { LINES(bomb_lines) } }, { "zoom", { LINES(zoom_lines) } }, { "look", { LINES(look_lines) } }, { "prev", { LINES(prev_lines) } }, { "next", { LINES(next_lines) } },
	{ "escape", { LINES(menu_lines) } }, { "pause game", { LINES(pause_lines) } }, { "quicksave", { LINES(save_lines) } }, { "quickload", { LINES(load_lines) } }, { "restart", { LINES(reset_lines) } },
	{ "skip", { LINES(skip_lines) } }, { "help", { LINES(help_lines) } }, { "screenshot", { LINES(camera_lines) } },
};
static const picture_t drop = { LINES(drop_lines) }, go = { LINES(go_lines) }, places = { LINES(places_lines) };
static const picture_t use_pictures[4] = { { LINES(hand_lines) }, { LINES(way_lines) }, { LINES(ladder_up_lines) }, { LINES(ladder_down_lines) } };

// The controls. Their places are in heights of the window (widths, if it is higher than wide), from the left (negative: right) and from the
// bottom (negative: top) edge. On a wide screen most of them stand beside the menus and displays, which are 4:3.
enum { PAD, JUMP_C, FIRE_C, KICK_C, USE_C, BOMB_C, WEAPON_C, LOOK_C, GO_C, MENU_C, CONTROLS };
static const struct { const char *name; int offer, key; float r; picture_t picture; } controls[CONTROLS] = {
	{ "pad", PO_PAD, -1, 0.17f, { LINES(pad_lines) } }, { "jump", PO_JUMP, JUMP, 0.095f, { LINES(jump_lines) } }, { "fire", PO_FIRE, ATTACK, 0.095f, { LINES(attack_lines) } },
	{ "kick", PO_KICK, KICK, 0.08f, { LINES(kick_lines) } }, { "use", PO_USE, -1, 0.08f, { LINES(hand_lines) } }, { "bomb", PO_BOMB, PIPEBOMB, 0.065f, { LINES(bomb_lines) } },
	{ "weapon", PO_WEAPON, -1, 0.065f, { LINES(pistol_lines) } }, { "look", PO_LOOK, LOOK, 0.055f, { LINES(look_lines) } }, { "go", PO_GO, -1, 0.07f, { LINES(skip_lines) } },
	{ "menu", PO_MENU, -1, 0.055f, { LINES(menu_lines) } },
};

// Buttons that the player has added
enum { EXTRAS = 8, ALL_CONTROLS = CONTROLS + EXTRAS };
static const float EXTRA_R = 0.055f;

// Settings, kept with those of the engine in config.cfg
static cvar_t touch_size = { "touch_size", "100", 0, 0, true };       // percent
static cvar_t touch_alpha = { "touch_alpha", "80", 0, 0, true };      // percent
static cvar_t touch_mirror = { "touch_mirror", "0", 0, 0, true };     // for the left hand
static cvar_t touch_all = { "touch_all", "0", 0, 0, true };           // all controls, always
// Place and, if it is not 100, size in percent; 0: the player does not want this one. Those of his own have the action behind these numbers, or are "0".
static cvar_t touch_at[ALL_CONTROLS] = {
	{ "touch_at_pad", "0.23 0.27", 2, 0, true }, { "touch_at_jump", "-0.12 0.20", 2, 0, true }, { "touch_at_fire", "-0.33 0.205", 2, 0, true },
	{ "touch_at_kick", "-0.12 0.395", 2, 0, true }, { "touch_at_use", "-0.32 0.41", 2, 0, true }, { "touch_at_bomb", "-0.10 0.57", 2, 0, true },
	{ "touch_at_weapon", "-0.27 0.59", 2, 0, true }, { "touch_at_look", "-0.10 0.715", 2, 0, true }, { "touch_at_go", "-0.12 -0.12", 2, 0, true },
	{ "touch_at_menu", "0.09 -0.09", 2, 0, true },
	{ "touch_button1", "0", 0, 0, true }, { "touch_button2", "0", 0, 0, true }, { "touch_button3", "0", 0, 0, true }, { "touch_button4", "0", 0, 0, true },
	{ "touch_button5", "0", 0, 0, true }, { "touch_button6", "0", 0, 0, true }, { "touch_button7", "0", 0, 0, true }, { "touch_button8", "0", 0, 0, true },
};
static struct { float x, y; int size, action; } spot[ALL_CONTROLS];   // the same as numbers; action: of an extra one, -1: there is none

static void read_spot(int c)
{
	int n = 0;
	char what[32] = "";

	spot[c].x = spot[c].y = 0.0f;
	spot[c].size = 100;
	n = sscanf(touch_at[c].get_string(), "%f %f %d %31[^\n]", &spot[c].x, &spot[c].y, &spot[c].size, what);
	spot[c].size = spot[c].size <= 0 ? 0 : v_clamp(spot[c].size, 50, 200);
	spot[c].action = c >= CONTROLS && n == 4 ? port_action_find(what) : -1;
}

static void write_spot(int c)
{
	char text[64];

	if (c < CONTROLS)
		snprintf(text, sizeof(text), spot[c].size == 100 ? "%.3f %.3f" : "%.3f %.3f %d", spot[c].x, spot[c].y, spot[c].size);
	else if (spot[c].action >= 0)
		snprintf(text, sizeof(text), "%.3f %.3f %d %s", spot[c].x, spot[c].y, spot[c].size, port_input->action(spot[c].action)->what);
	else
		strcpy(text, "0");
	touch_at[c].set(text);
	read_spot(c);
}

enum { STAY_MS = 600, FADE_MS = 300, LIST_MS = 300 };
static bool offered[ALL_CONTROLS], held[ALL_CONTROLS];
static unsigned int last_time[ALL_CONTROLS];  // when the control was of use the last time, 0: long ago
static int offer_now;
static port_use_t use_now;
static int area_x, area_y, area_w, area_h, unit;

static int percent(cvar_t *v, int low, int high)
{
	int n = v_atoi(v->get_string());
	return n < low ? low : n > high ? high : n;
}

// What port_controls has: a dark ground, the controls, the knob of the pad, an open list or the buttons of the page for the places, and
// the button that opens this page
enum { GROUND, FIRST_CONTROL, KNOB = FIRST_CONTROL + ALL_CONTROLS, SLOTS, OPEN = SLOTS + 12, DRAWN };
typedef char all_drawn[DRAWN == PORT_CONTROLS ? 1 : -1];

enum { NOTHING, POINTER, CONTROL, DRAG, POINTS, SCROLL };  // what a finger does from its first touch to its last

// A mouse points before it clicks, a finger does both at once. Some lines of the main menu open when something points at them, and what is in them would get
// the click of the same touch: NEW GAME would start a game. So a finger points first, and clicks three frames of the game later unless a line has opened under it.
static struct { bool on, lifted; int finger; unsigned int frame, time; const void *group; port_event_t place; } click;
static struct { int what, control, dx, dy; } fingers[PORT_FINGERS];

static port_control_t &at(int c) { return port_controls[FIRST_CONTROL + c]; }

static void press(int k, bool down)
{
	if (pressed[k] == down)
		return;
	pressed[k] = down;
	port_action_press(port_action_find(impulse_names[k]), down);
}

static void tap(const char *what)
{
	int i = port_action_find(what);

	port_action_press(i, true);  // the engine keeps the second of the two events for its next frame
	port_action_press(i, false);
}

// The directions come from the pad and from the button "use", which stands for up (or down, to a ladder below). The game wants a new press of up
// there: when the thumb holds it already, it is let go for one frame of the game.
static bool pad_way[4];
static int use_key;
static int again = -1;
static unsigned int again_frame;

static void ways()
{
	for (int k = LEFT; k <= DOWN; k++) {
		bool down = pad_way[k];
		if (held[USE_C] && k >= UP)
			down = k == use_key;
		press(k, down && k != again);
	}
}

// Eight directions, but those to the side are wider: up and down do other things than walking. The pad follows a thumb that leaves it.
static void move(int x, int y)
{
	port_control_t &c = at(PAD);
	float dx = (x - c.x) / c.r, dy = (c.y - y) / c.r, d = sqrtf(dx * dx + dy * dy);
	bool far = d > 0.2f;

	pad_way[LEFT] = far && dx < -0.4f * fabsf(dy);
	pad_way[RIGHT] = far && dx > 0.4f * fabsf(dy);
	pad_way[UP] = far && dy > 0.65f * fabsf(dx);
	pad_way[DOWN] = far && dy < -0.65f * fabsf(dx);
	ways();
	if (d > 1.0f) {
		c.x += dx * c.r * (1.0f - 1.0f / d);
		c.y -= dy * c.r * (1.0f - 1.0f / d);
	}
	port_control_t &knob = port_controls[KNOB];
	knob.x = (float)x;
	knob.y = (float)y;
	knob.r = 0.4f * c.r;
}

// Two buttons have a list, which opens when they are held or when the finger goes up or down; it chooses there. The one for weapons: a tap takes the next
// weapon, a short way to the side the one before or the next; every weapon has its own place in the list, two rows of four. The game itself does "weap" for
// the impulses prev and next. The one for the menu: a tap opens the menu; the list has what else a keyboard has keys for.
static int list_x, list_y, target;       // target: -1 none, the place in the list, or an impulse
enum { TO_PREV = 12, TO_NEXT };
static unsigned int list_time;
static bool list_open;
static const char *const quick[] = { "pause game", "quicksave", "quickload", "restart", "help", "screenshot" };
enum { QUICK = sizeof(quick) / sizeof(quick[0]) };

static int list_has(int c) { return c == WEAPON_C ? port_situation.weapons : (offer_now & PO_PAD) && !port_situation.paused ? (1 << QUICK) - 1 : 0; }

static void place_list(int o)
{
	const port_control_t &c = at(o);
	int row = o == WEAPON_C ? 4 : QUICK / 2;
	float s = unit * percent(&touch_size, 60, 140) * 0.0013f, left = c.x - 0.5f * row * s, dy = c.y - c.r - 2.0f * s < area_y ? s : -s;

	left = v_clamp(left, area_x + 0.5f * s, area_x + area_w - (row - 0.5f) * s);
	for (int i = 0; i < 2 * row; i++) {
		port_control_t &d = port_controls[SLOTS + i];
		d.x = left + i % row * s;
		d.y = c.y + (dy < 0.0f ? -c.r : c.r) + (0.6f + i / row) * dy;
		d.r = 0.45f * s;
	}
}

static void choose(int o, int x, int y)
{
	const port_control_t &c = at(o);
	float dx = x - list_x, dy = y - list_y, best = 1.5f * c.r;

	if (dx * dx + dy * dy > 0.25f * c.r * c.r && (o == WEAPON_C || list_has(o)))
		list_open = true;
	if (!list_open)
		return;
	target = -1;
	place_list(o);
	for (int i = 0; i < 8; i++) {
		float ax = x - port_controls[SLOTS + i].x, ay = y - port_controls[SLOTS + i].y, d = sqrtf(ax * ax + ay * ay);
		if (list_has(o) >> i & 1 && d < best) {
			best = d;
			target = i;
		}
	}
	if (o == WEAPON_C && target < 0 && fabsf(dx) > 0.8f * c.r && fabsf(dx) > fabsf(dy))
		target = dx < 0.0f ? TO_PREV : TO_NEXT;
}

static void take(int o)
{
	char command[16];

	if (o == MENU_C) {
		if (!list_open)
			tap("escape");
		else if (target >= 0)
			tap(quick[target]);
	} else if (target >= TO_PREV)
		tap(target == TO_PREV ? "prev" : "next");
	else if (target >= 0) {
		snprintf(command, sizeof(command), "weap %d", target);
		tap(command);
	}
}

static void control(int c, bool down)
{
	static const char *go_on;

	held[c] = at(c).down = down;
	if (c >= CONTROLS) {
		port_action_press(spot[c].action, down);
		return;
	}
	if (controls[c].key >= 0)
		press(controls[c].key, down);
	switch (c) {
	case PAD:
		if (!down) {
			memset(pad_way, 0, sizeof(pad_way));
			ways();
		}
		break;
	case USE_C:
		if (down) {
			use_key = use_now == PU_LADDER_DOWN ? DOWN : UP;
			if (pressed[use_key]) {
				again = use_key;
				again_frame = port_situation.frame;
			}
		}
		ways();
		break;
	case WEAPON_C:
	case MENU_C:
		if (down) {
			target = c == WEAPON_C ? TO_NEXT : -1;
			list_open = false;
			list_time = port_ms();
		} else
			take(c);
		break;
	case GO_C:
		if (down)
			go_on = port_situation.skip ? "skip" : port_situation.paused ? "pause game" : "look";  // any key ends the view; this one does nothing else
		port_action_press(port_action_find(go_on), down);
		break;
	}
}

static bool is_near(const port_control_t &c, int x, int y, float far, float *distance)
{
	float dx = x - c.x, dy = y - c.y, d = sqrtf(dx * dx + dy * dy) / c.r;

	if (c.alpha <= 0.0f || d > far || d >= *distance)
		return false;
	*distance = d;
	return true;
}

static bool is_on(cvar_t *v) { return v->get_string()[0] == '1'; }

static void step(cvar_t *v, int by, int low, int high)
{
	char text[16];

	snprintf(text, sizeof(text), "%d", percent(v, low, high) + by);
	v->set(text);
	snprintf(text, sizeof(text), "%d", percent(v, low, high));
	v->set(text);
}

// The page for the places: every control can be drawn to another place. The last one that was touched is the chosen one: size and bin are for it alone, and
// one of the player's own gets another action. Without one the size is that of all.
enum { SMALLER, BIGGER, FAINTER, STRONGER, MIRROR, ALL, ADD, CHANGE, REMOVE, RESET, DONE, TOOLS };
static bool editing;
static int chosen = -1;
static const picture_t tool_pictures[TOOLS] = {
	{ LINES(small_lines) }, { LINES(big_lines) }, { LINES(glass_lines) }, { LINES(glass_lines) }, { LINES(mirror_lines) }, { LINES(all_lines) },
	{ LINES(add_lines) }, { LINES(change_lines) }, { LINES(remove_lines) }, { LINES(reset_lines) }, { LINES(done_lines) },
};

bool port_touch_has(int action)
{
	for (int c = CONTROLS; c < ALL_CONTROLS; c++)
		if (spot[c].action == action)
			return true;
	return false;
}

bool port_touch_put(int action, bool on)
{
	static const float places[][2] = { { 0.24f, -0.09f }, { 0.39f, -0.09f }, { -0.27f, -0.09f }, { -0.42f, -0.09f }, { 0.09f, -0.24f }, { 0.09f, -0.39f }, { -0.5f, 0.36f }, { -0.44f, 0.54f } };
	int c, free = -1;

	for (c = CONTROLS; c < ALL_CONTROLS; c++) {
		if (spot[c].action == action) {
			if (on)
				return true;
			spot[c].action = -1;
			write_spot(c);
		} else if (spot[c].action < 0)
			free = c;
	}
	if (!on)
		return true;
	if (free < 0)
		return false;
	for (int k = 0; k < EXTRAS; k++) {  // the first place where none of the others is
		bool taken = false;
		for (c = CONTROLS; c < ALL_CONTROLS; c++)
			taken = taken || (spot[c].action >= 0 && fabsf(spot[c].x - places[k][0]) < 0.1f && fabsf(spot[c].y - places[k][1]) < 0.1f);
		if (taken)
			continue;
		spot[free].x = places[k][0];
		spot[free].y = places[k][1];
		break;
	}
	spot[free].size = 100;
	spot[free].action = action;
	write_spot(free);
	chosen = free;
	return true;
}

// Another action for this one of the player's own, or a new one with the first that has none
static void next_action(int c)
{
	int n = port_input->count(), from = c >= 0 ? spot[c].action : port_action_find("pause game") - 1;

	for (int k = 1; k <= n; k++) {
		int a = (from + k) % n;
		if (port_touch_has(a) || !strcmp(port_input->action(a)->what, "escape"))
			continue;
		if (c < 0)
			port_touch_put(a, true);
		else {
			spot[c].action = a;
			write_spot(c);
		}
		return;
	}
}

// Sizes for the hand and the screen. What the player has made himself is kept while he tries the others.
int port_touch_preset(int by)
{
	static const char *const sizes[PT_CUSTOM] = { "100", "75", "130" };
	static char own[CONTROLS + 1][32];
	int c, now = PT_CUSTOM;

	for (int k = 0; k < PT_CUSTOM; k++)
		if (!strcmp(touch_size.get_string(), sizes[k]))
			now = k;
	for (c = 0; c < CONTROLS; c++)
		if (strcmp(touch_at[c].get_string(), touch_at[c].def_text))
			now = PT_CUSTOM;
	if (!by)
		return now;
	if (now == PT_CUSTOM) {
		for (c = 0; c < CONTROLS; c++)
			v_strncpy0(own[c], touch_at[c].get_string(), sizeof(own[c]));
		v_strncpy0(own[CONTROLS], touch_size.get_string(), sizeof(own[c]));
	}
	int n = own[CONTROLS][0] ? PT_CUSTOM + 1 : (int)PT_CUSTOM;
	now = (now + by + n) % n;
	touch_size.set(now == PT_CUSTOM ? own[CONTROLS] : sizes[now]);
	for (c = 0; c < CONTROLS; c++) {
		touch_at[c].set(now == PT_CUSTOM ? own[c] : touch_at[c].def_text);
		read_spot(c);
	}
	return now;
}

void port_touch_defaults()
{
	touch_size.set(touch_size.def_text);
	touch_alpha.set(touch_alpha.def_text);
	touch_mirror.set(touch_mirror.def_text);
	touch_all.set(touch_all.def_text);
	for (int c = 0; c < ALL_CONTROLS; c++) {
		touch_at[c].set(touch_at[c].def_text);
		read_spot(c);
	}
	chosen = -1;
}

void port_touch_edit()
{
	editing = true;
	chosen = -1;
}

static bool is_tool(int t)  // it does something now
{
	return t == CHANGE ? chosen >= CONTROLS : t == REMOVE ? chosen >= 0 && chosen != MENU_C && chosen != PAD : true;
}

static void tool(int t)
{
	if (!is_tool(t))
		return;
	switch (t) {
	case SMALLER:
	case BIGGER:
		if (chosen >= 0 && spot[chosen].size) {
			spot[chosen].size = v_clamp(spot[chosen].size + (t == BIGGER ? 10 : -10), 50, 200);
			write_spot(chosen);
		} else
			step(&touch_size, t == BIGGER ? 10 : -10, 60, 140);
		break;
	case FAINTER: step(&touch_alpha, -10, 20, 100); break;
	case STRONGER: step(&touch_alpha, 10, 20, 100); break;
	case MIRROR: touch_mirror.set(is_on(&touch_mirror) ? "0" : "1"); break;
	case ALL: touch_all.set(is_on(&touch_all) ? "0" : "1"); break;
	case ADD: next_action(-1); break;
	case CHANGE: next_action(chosen); break;
	case REMOVE:
		if (chosen >= CONTROLS)
			spot[chosen].action = -1;
		else
			spot[chosen].size = spot[chosen].size ? 0 : 100;  // these come back the same way
		write_spot(chosen);
		if (chosen >= CONTROLS)
			chosen = -1;
		break;
	case RESET:
		port_touch_defaults();
		break;
	case DONE:
		editing = false;
		port_touch_reset();
		break;
	}
}

static void drag(int c, int x, int y)
{
	float scale = unit * percent(&touch_size, 60, 140) * 0.01f, dx = (float)(x - area_x), dy = (float)(area_y + area_h - y);

	if (dx > 0.5f * area_w)
		dx -= area_w;
	if (dy > 0.5f * area_h)
		dy -= area_h;
	if (is_on(&touch_mirror))
		dx = -dx;
	spot[c].x = dx / scale;
	spot[c].y = dy / scale;
	write_spot(c);
}

static void pointer(const port_event_t &p, port_event_type_t type)
{
	port_event_t e;

	memset(&e, 0, sizeof(e));
	e.type = PE_POINTER;
	e.x = p.x;
	e.y = p.y;
	port_handle(e);
	if (type != PE_POINTER) {
		e.type = type;
		port_handle(e);
	}
}

// A finger that moves along a list moves the list, and does not click. When it leaves fast the list goes on for a while.
static struct { int start, y; bool moving; float speed, rest; unsigned int time; } scroll;  // speed: lines in a second

static float line_height()
{
	int w, h;
	port_window_size(&w, &h);
	return port_list_line() * 0.5f * h;
}

static bool in_list(const port_event_t &p)
{
	int w, h;
	port_window_size(&w, &h);
	return port_list_at(2.0f * p.x / w - 1.0f, 1.0f - 2.0f * p.y / h);
}

static void scroll_to(int y)
{
	float line = line_height();
	int n = (int)((scroll.y - y) / line);
	unsigned int now = port_ms(), passed = now - scroll.time;

	if (abs(y - scroll.start) > 0.6f * line)
		scroll.moving = true;
	if (!scroll.moving || !n)
		return;
	port_list_move(n);
	scroll.y -= (int)(n * line);
	scroll.speed = passed ? v_clamp(n * 1000.0f / passed, -60.0f, 60.0f) : scroll.speed;
	scroll.time = now;
}

static void scroll_frame()
{
	static unsigned int last;
	unsigned int now = port_ms();
	float time = (now - last) * 0.001f;

	last = now;
	for (int i = 0; i < PORT_FINGERS; i++)
		if (fingers[i].what == SCROLL)
			return;
	if (scroll.speed == 0.0f || time > 0.2f)
		return;
	scroll.rest += scroll.speed * time;
	scroll.speed *= expf(-4.0f * time);
	port_list_move((int)scroll.rest);
	scroll.rest -= (int)scroll.rest;
	if (fabsf(scroll.speed) < 2.0f || !port_list_shown())
		scroll.speed = scroll.rest = 0.0f;
}

void port_touch_list_end() { scroll.speed = scroll.rest = 0.0f; }

static void begin_click(const port_event_t &p, bool lifted)
{
	click.on = true;
	click.lifted = lifted;
	click.finger = p.code;
	click.frame = port_situation.frame;
	click.time = port_ms();
	click.group = port_situation.group;
	click.place = p;
	pointer(p, PE_POINTER);
}

static void finger_down(const port_event_t &p)
{
	float distance = 99.0f;
	int i, c = -1;

	fingers[p.code].what = NOTHING;
	if (editing) {
		for (i = 0; i < TOOLS; i++)
			if (is_near(port_controls[SLOTS + i], p.x, p.y, 1.2f, &distance))
				c = i;
		if (c >= 0) {
			tool(c);
			return;
		}
		for (i = 0; i < ALL_CONTROLS; i++)
			if (!held[i] && is_near(at(i), p.x, p.y, 1.2f, &distance))
				c = i;
		chosen = c;
		if (c < 0)
			return;
		fingers[p.code].what = DRAG;
		fingers[p.code].dx = (int)at(c).x - p.x;
		fingers[p.code].dy = (int)at(c).y - p.y;
		held[c] = true;
	} else if (!inp_game_keys) {
		if (is_near(port_controls[OPEN], p.x, p.y, 1.2f, &distance)) {
			port_touch_edit();
			return;
		}
		if (at(MENU_C).alpha > 0.0f && is_near(at(MENU_C), p.x, p.y, 1.2f, &distance)) {
			if (!port_capture_end())
				tap("escape");
			return;
		}
		for (i = 0; i < PORT_FINGERS; i++)
			if (fingers[i].what == POINTER || fingers[i].what == POINTS || fingers[i].what == SCROLL)
				return;
		if (click.on)
			return;  // of a finger that is gone already
		if (in_list(p)) {  // it may be there to move it, so it clicks when it leaves
			fingers[p.code].what = SCROLL;
			scroll.y = scroll.start = p.y;
			scroll.moving = scroll.speed != 0.0f;
			scroll.speed = 0.0f;
			scroll.time = port_ms();
			pointer(p, PE_POINTER);
			return;
		}
		fingers[p.code].what = POINTS;
		begin_click(p, false);
		return;
	} else if (port_controls_shown) {
		// A thumb is not exact: the nearest control within a third more than its picture. The pad is wherever the thumb comes down in its half.
		for (i = PAD + 1; i < ALL_CONTROLS; i++)
			if (!held[i] && is_near(at(i), p.x, p.y, 1.35f, &distance))
				c = i;
		bool left = 2 * (p.x - area_x) < area_w;
		if (c < 0 && !held[PAD] && at(PAD).alpha > 0.0f && left != is_on(&touch_mirror)) {
			c = PAD;
			at(PAD).x = (float)p.x;
			at(PAD).y = (float)p.y;
			move(p.x, p.y);
		}
		if (c < 0 && !port_situation.skip && port_situation.offer == PO_GO)
			c = GO_C;  // "press any key"
		if (c < 0)
			return;
		fingers[p.code].what = CONTROL;
		if (c == WEAPON_C || c == MENU_C) {
			list_x = p.x;
			list_y = p.y;
		}
		control(c, true);
	}
	fingers[p.code].control = c;
}

static void click_frame()
{
	if (!click.on || (port_situation.frame - click.frame < 3 && port_ms() - click.time < 500))  // the time: should the game stand still
		return;
	click.on = false;
	bool opened = port_situation.group && port_situation.group != click.group;
	if (!click.lifted)
		fingers[click.finger].what = opened ? NOTHING : POINTER;
	if (opened)
		return;
	pointer(click.place, PE_BUTTON_DOWN);
	if (click.lifted)
		pointer(click.place, PE_BUTTON_UP);
}

static void finger_move(const port_event_t &p)
{
	int c = fingers[p.code].control;

	switch (fingers[p.code].what) {
	case POINTER:
		pointer(p, PE_POINTER);
		break;
	case SCROLL:
		scroll_to(p.y);
		break;
	case POINTS:
		break;  // the click is for the place that was touched
	case DRAG:
		drag(c, p.x + fingers[p.code].dx, p.y + fingers[p.code].dy);
		break;
	case CONTROL:
		if (c == PAD)
			move(p.x, p.y);
		else if (c == WEAPON_C || c == MENU_C)
			choose(c, p.x, p.y);
		else if (c == JUMP_C || c == KICK_C) {  // the thumb slides from one to the other
			int other = JUMP_C + KICK_C - c;
			float d = 99.0f;
			is_near(at(c), p.x, p.y, 99.0f, &d);
			if (!held[other] && is_near(at(other), p.x, p.y, 1.1f, &d)) {
				control(c, false);
				control(other, true);
				fingers[p.code].control = other;
			}
		}
		break;
	}
}

void port_touch(const port_event_t &p)
{
	port_device = PD_TOUCH;
	if (p.type == PE_FINGER_DOWN)
		finger_down(p);
	else if (p.type == PE_FINGER_MOVE)
		finger_move(p);
	else {
		if (fingers[p.code].what == POINTER)
			pointer(p, PE_BUTTON_UP);
		if (fingers[p.code].what == POINTS)
			click.lifted = true;
		if (fingers[p.code].what == SCROLL) {
			if (!scroll.moving)
				begin_click(p, true);
			else if (port_ms() - scroll.time > 100)
				scroll.speed = 0.0f;  // it stood still at the end
		}
		if (fingers[p.code].what == CONTROL)
			control(fingers[p.code].control, false);
		if (fingers[p.code].what == DRAG)
			held[fingers[p.code].control] = false;
		fingers[p.code].what = NOTHING;
	}
}

// The app went to the background: the fingers are gone, and the engine has released all keys itself (inp_set_active).
void port_touch_reset()
{
	memset(fingers, 0, sizeof(fingers));
	click.on = false;
	memset(pressed, 0, sizeof(pressed));
	memset(held, 0, sizeof(held));
	memset(pad_way, 0, sizeof(pad_way));
	again = -1;
}

static void place(int c, float scale)
{
	port_control_t &d = at(c);
	float x = spot[c].x, y = spot[c].y;

	d.r = (c < CONTROLS ? controls[c].r : EXTRA_R) * unit * scale * (spot[c].size ? spot[c].size : 100) * 0.01f;
	if (is_on(&touch_mirror))
		x = -x;
	x = x * unit * scale + (x < 0.0f ? area_x + area_w : area_x);
	y = (y < 0.0f ? area_y : area_y + area_h) - y * unit * scale;
	d.x = v_clamp(x, area_x + d.r, area_x + area_w - d.r);
	d.y = v_clamp(y, area_y + d.r, area_y + area_h - d.r);
}

static const picture_t &picture_of(int action)
{
	const char *what = port_input->action(action)->what;

	if (!strncmp(what, "weap ", 5))
		return weapon_pictures[what[5] - '0' & 7];
	for (size_t i = 0; i < sizeof(action_pictures) / sizeof(action_pictures[0]); i++)
		if (!_stricmp(what, action_pictures[i].what))
			return action_pictures[i].picture;
	return go;
}

// Whether one of the player's own buttons does something now
static bool is_of_use(int action)
{
	const port_situation_t &s = port_situation;
	const char *what = port_input->action(action)->what;

	if (!strcmp(what, "skip"))
		return s.skip;
	if (!strcmp(what, "pause game") && s.paused)
		return true;
	if (!strcmp(what, "escape"))
		return (s.offer & PO_MENU) != 0;
	return s.offer & PO_PAD && (strncmp(what, "weap ", 5) || s.weapons >> (what[5] - '0') & 1);
}

static void picture(port_control_t &c, const picture_t &p)
{
	c.lines = p.lines;
	c.line_count = p.count;
}

static void button(int i, float x, float y, float r, const picture_t &p, bool down, float alpha)
{
	port_control_t &c = port_controls[i];

	c.x = x;
	c.y = y;
	c.r = r;
	c.down = down;
	c.alpha = alpha;
	picture(c, p);
}

void port_touch_frame()
{
	static bool registered;
	int c;

	if (!registered) {
		registered = true;
		cvar_register_variable(&touch_size, false);
		cvar_register_variable(&touch_alpha, false);
		cvar_register_variable(&touch_mirror, false);
		cvar_register_variable(&touch_all, false);
		for (c = 0; c < ALL_CONTROLS; c++) {
			cvar_register_variable(&touch_at[c], false);
			read_spot(c);
		}
	}
	if (again >= 0 && (again_frame != port_situation.frame || !held[USE_C])) {
		again = -1;
		ways();
	}
	click_frame();
	scroll_frame();
	bool wanted = port_device == PD_TOUCH, game = inp_game_keys || port_touch_draw, menu = !inp_game_keys && port_situation.menu;
	if (editing && !(wanted && menu)) {
		editing = false;
		port_touch_reset();
	}
	port_controls_shown = wanted && (game || menu);
	for (c = 0; c < PORT_CONTROLS; c++)
		port_controls[c].alpha = port_controls[c].shade = 0.0f;
	if (!port_controls_shown) {
		memset(last_time, 0, sizeof(last_time));
		return;
	}
	port_finger_area(&area_x, &area_y, &area_w, &area_h);
	unit = area_h < area_w ? area_h : area_w;
	unsigned int now = port_ms();
	float scale = percent(&touch_size, 60, 140) * 0.01f, alpha = percent(&touch_alpha, 20, 100) * 0.01f;
	const port_situation_t &s = port_situation;

	offer_now = s.offer | (is_on(&touch_all) && s.offer & PO_PAD ? PO_JUMP | PO_FIRE | PO_KICK | PO_USE | PO_BOMB | PO_WEAPON | PO_LOOK | PO_MENU : 0);
	if (s.offer & PO_USE && !held[USE_C])
		use_now = s.use;
	else if (!(s.offer & PO_USE) && offer_now & PO_USE)
		use_now = PU_HAND;
	for (c = 0; c < ALL_CONTROLS; c++) {
		port_control_t &d = at(c);
		if (c != PAD || !held[PAD])
			place(c, scale);
		d.down = held[c];
		if (c >= CONTROLS && spot[c].action < 0) {
			last_time[c] = 0;
			continue;
		}
		picture(d, c < CONTROLS ? controls[c].picture : picture_of(spot[c].action));
		offered[c] = c < CONTROLS ? (offer_now & controls[c].offer) != 0 && spot[c].size : is_of_use(spot[c].action);
		if (editing) {
			d.alpha = spot[c].size ? alpha : 0.25f;
			d.down = c == chosen;
		} else if (game) {
			// It is there at once and goes late, so that it does not flicker at the edge of an area; one that a finger holds stays.
			if (offered[c] || held[c])
				last_time[c] = now ? now : 1;
			unsigned int gone = now - last_time[c];
			d.alpha = !last_time[c] || gone >= STAY_MS + FADE_MS ? 0.0f : gone <= STAY_MS ? alpha : alpha * (STAY_MS + FADE_MS - gone) / FADE_MS;
		} else
			last_time[c] = 0;
	}
	picture(at(USE_C), use_pictures[editing ? PU_HAND : use_now]);
	picture(at(WEAPON_C), weapon_pictures[s.weapon & 7]);
	if (s.jetpack && !editing)
		picture(at(JUMP_C), drop);
	if (!s.skip && !editing)
		picture(at(GO_C), go);
	if (editing) {
		port_control_t &ground = port_controls[GROUND];
		ground.x = area_x + 0.5f * area_w;
		ground.y = area_y + 0.5f * area_h;
		ground.r = (float)(area_w + area_h);
		ground.line_count = 0;
		ground.alpha = 1.0f;
		ground.shade = 0.8f;
		for (int t = 0; t < TOOLS; t++)
			button(SLOTS + t, ground.x + (t % 6 - (t < 6 ? 2.5f : 2.0f)) * 0.15f * unit, area_y + (0.25f + t / 6 * 0.15f) * unit, 0.062f * unit, tool_pictures[t],
				(t == MIRROR && is_on(&touch_mirror)) || (t == ALL && is_on(&touch_all)), t == FAINTER ? 0.5f : is_tool(t) ? 1.0f : 0.25f);
	} else if (!game) {
		// The button that has opened the menu closes it, too. Wherever the player has put it, here it is in a corner at the top and not over the menu:
		// the left one, or the right one if his is on that side. The button for the places has the other.
		port_control_t &d = at(MENU_C);
		bool right = s.over_game && d.x > area_x + 0.5f * area_w;
		if (s.over_game) {
			float edge = d.r > 0.09f * unit * scale ? d.r : 0.09f * unit * scale;
			offered[MENU_C] = true;
			d.alpha = alpha;
			d.x = right ? area_x + area_w - edge : area_x + edge;
			d.y = area_y + edge;
		}
		button(OPEN, right ? area_x + 0.08f * unit : area_x + area_w - 0.08f * unit, area_y + 0.08f * unit, 0.055f * unit, places, false, alpha);
	} else if (held[PAD]) {
		port_control_t &knob = port_controls[KNOB];
		knob.line_count = 0;
		knob.down = true;
		knob.alpha = alpha;
	}
	int o = held[MENU_C] ? MENU_C : WEAPON_C;
	if (held[o] && !editing) {
		if (now - list_time > LIST_MS && !list_open && list_has(o)) {
			list_open = true;
			target = -1;
		}
		place_list(o);
		for (int i = 0; i < 8 && list_open; i++)
			if (list_has(o) >> i & 1) {
				port_control_t &d = port_controls[SLOTS + i];
				for (c = 0; c < ALL_CONTROLS; c++)  // what lies under it
					if (c != o && fabsf(at(c).x - d.x) < at(c).r + d.r && fabsf(at(c).y - d.y) < at(c).r + d.r)
						at(c).alpha = 0.0f;
				d.alpha = 1.0f;
				d.down = i == target;
				picture(d, o == WEAPON_C ? weapon_pictures[i] : picture_of(port_action_find(quick[i])));
			}
	}
}

// Tests: the state of the player and his weapon, the controls that are there (a dash before one that is only fading), those that are held, and the impulses that they drive
void port_touch_state(char *text, int size)
{
	int c, n = snprintf(text, size, "%d/%d%s:", port_situation.state, port_situation.weapon, editing ? " places" : port_controls[OPEN].alpha > 0.0f ? " menu" : "");

	for (c = 0; c < ALL_CONTROLS && port_controls_shown; c++)
		if (at(c).alpha > 0.0f)
			n += snprintf(text + n, size - n, offered[c] || editing ? " %s" : " -%s", c < CONTROLS ? controls[c].name : port_input->action(spot[c].action)->what);
	for (c = 0; c < 8 && list_open && (held[WEAPON_C] || held[MENU_C]); c++)
		if (port_controls[SLOTS + c].alpha > 0.0f)
			n += snprintf(text + n, size - n, " %d", c);
	n += snprintf(text + n, size - n, " |");
	for (c = 0; c < ALL_CONTROLS; c++)
		if (held[c])
			n += snprintf(text + n, size - n, " %s", c < CONTROLS ? controls[c].name : touch_at[c].name);
	n += snprintf(text + n, size - n, " |");
	for (c = 0; c < KEYS; c++)
		if (pressed[c])
			n += snprintf(text + n, size - n, " %s", impulse_names[c]);
}
