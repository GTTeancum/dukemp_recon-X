// Gamepads on SDL3. See port.h.
#include <SDL3/SDL.h>
#include "port.h"

static SDL_Gamepad *pads[PORT_PADS];
static int pad_count;
static SDL_JoystickID virtual_id;
static const SDL_GamepadButton order[] = { SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
	SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START,
	SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK };

// Opens the new ones and closes those that are gone; sdl_window.cpp calls it for the events of SDL.
void pads_changed()
{
	int n = 0, k = 0;
	for (int i = 0; i < pad_count; i++) {
		if (SDL_GamepadConnected(pads[i]))
			pads[k++] = pads[i];
		else
			SDL_CloseGamepad(pads[i]);
	}
	pad_count = k;
	SDL_JoystickID *ids = SDL_GetGamepads(&n);
	for (int i = 0; i < n && pad_count < PORT_PADS; i++)
		if (!SDL_GetGamepadFromID(ids[i]) && (!virtual_id || ids[i] == virtual_id) && (pads[pad_count] = SDL_OpenGamepad(ids[i])))
			pad_count++;
	SDL_free(ids);
}

int port_pads_count() { return pad_count; }

void port_pads_open()
{
	const char *test = SDL_getenv("DUKEMP_TEST_PAD");  // 0: none, not even one that is there; 1: only one that port_pad_test moves
	port_pads_close();
	if (test && *test == '0')
		return;
	if (test)
		SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");  // the window of a test is hidden
	if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
		return;
	if (test) {
		SDL_VirtualJoystickDesc d;
		SDL_INIT_INTERFACE(&d);
		d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
		d.naxes = SDL_GAMEPAD_AXIS_COUNT;
		d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
		d.name = "Test gamepad";
		virtual_id = SDL_AttachVirtualJoystick(&d);
	}
	pads_changed();
}

void port_pads_close()
{
	if (virtual_id)
		SDL_DetachVirtualJoystick(virtual_id);
	virtual_id = 0;
	while (pad_count)
		SDL_CloseGamepad(pads[--pad_count]);
	if (SDL_WasInit(SDL_INIT_GAMEPAD))
		SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

const char *port_pad_name(int i)
{
	const char *name = SDL_GetGamepadName(pads[i]);
	return name ? name : "Gamepad";
}

void port_pad_read(int i, port_pad_t *p)
{
	SDL_zerop(p);
	if (i >= pad_count)
		return;
	SDL_Gamepad *g = pads[i];
	SDL_UpdateGamepads();
	for (int b = 0; b < (int)SDL_arraysize(order); b++)
		p->buttons |= SDL_GetGamepadButton(g, order[b]) << b;
	p->x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;
	p->y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
	p->rx = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.0f;
	p->ry = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.0f;
	p->triggers[0] = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f;
	p->triggers[1] = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f;
	p->z = p->triggers[0] - p->triggers[1];
	p->right = SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) - SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
	p->down = SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN) - SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP);
}

bool port_pad_can_rumble(int i) { return SDL_GetBooleanProperty(SDL_GetGamepadProperties(pads[i]), SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false); }

void port_pad_rumble(int i, float strength)
{
	Uint16 s = (Uint16)(SDL_clamp(strength, 0.0f, 1.0f) * 65535.0f);
	SDL_RumbleGamepad(pads[i], s, s, s ? 60000 : 0);
}

// The words of the font of the menus: big letters without signs
void port_pad_title(int i, int control, char *text, int size)
{
	enum { XBOX, PLAYSTATION, NINTENDO, KINDS };
	static const char *const names[KINDS][24] = {
		{ "A", "B", "X", "Y", "LB", "RB", "BACK", "START", "L3", "R3", "STICK LEFT", "STICK RIGHT", "STICK UP", "STICK DOWN", "LT", "RT" },
		{ "CROSS", "CIRCLE", "SQUARE", "TRIANGLE", "L1", "R1", "SELECT", "START", "L3", "R3", 0, 0, 0, 0, "L2", "R2" },
		{ "B", "A", "Y", "X", "L", "R", "MINUS", "PLUS", "L3", "R3", 0, 0, 0, 0, "ZL", "ZR" },
	};
	static const char *const same[8] = { "D-PAD LEFT", "D-PAD RIGHT", "D-PAD UP", "D-PAD DOWN", "R-STICK LEFT", "R-STICK RIGHT", "R-STICK UP", "R-STICK DOWN" };
	SDL_Gamepad *g = i >= 0 && i < pad_count ? pads[i] : 0;
	int kind = XBOX;
	const char *name = 0;
#if defined(__vita__)
	kind = PLAYSTATION;
	name = control == 4 ? "L" : control == 5 ? "R" : 0;
#elif defined(__SWITCH__)
	kind = NINTENDO;
#else
	switch (g ? SDL_GetGamepadType(g) : SDL_GAMEPAD_TYPE_STANDARD) {
	case SDL_GAMEPAD_TYPE_PS3: kind = PLAYSTATION; break;
	case SDL_GAMEPAD_TYPE_PS4: kind = PLAYSTATION; name = control == 6 ? "SHARE" : control == 7 ? "OPTIONS" : 0; break;
	case SDL_GAMEPAD_TYPE_PS5: kind = PLAYSTATION; name = control == 6 ? "CREATE" : control == 7 ? "OPTIONS" : 0; break;
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: kind = NINTENDO; break;
	default: break;
	}
#endif
	if (g && control < 4)  // some have other letters than others of their kind
		switch (SDL_GetGamepadButtonLabel(g, order[control])) {
		case SDL_GAMEPAD_BUTTON_LABEL_A: name = "A"; break;
		case SDL_GAMEPAD_BUTTON_LABEL_B: name = "B"; break;
		case SDL_GAMEPAD_BUTTON_LABEL_X: name = "X"; break;
		case SDL_GAMEPAD_BUTTON_LABEL_Y: name = "Y"; break;
		default: break;
		}
	if (!name && control >= 16)
		name = same[control - 16];
	if (!name)
		name = names[kind][control] ? names[kind][control] : names[XBOX][control];
	SDL_strlcpy(text, name, size);
}

void port_pad_test(float x, float y, float rx, float ry, int buttons)
{
	if (!virtual_id || !pad_count)
		return;
	SDL_Joystick *j = SDL_GetGamepadJoystick(pads[0]);
	SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTX, (Sint16)(x * 32767));
	SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTY, (Sint16)(y * 32767));
	SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_RIGHTX, (Sint16)(rx * 32767));
	SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_RIGHTY, (Sint16)(ry * 32767));
	for (int b = 0; b < (int)SDL_arraysize(order); b++)
		SDL_SetJoystickVirtualButton(j, order[b], (buttons >> b) & 1);
	for (int t = 0; t < 2; t++)
		SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFT_TRIGGER + t, (buttons >> (10 + t)) & 1 ? 32767 : -32768);
	for (int b = 0; b < 4; b++)
		SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_DPAD_UP + b, (buttons >> (12 + b)) & 1);
}
