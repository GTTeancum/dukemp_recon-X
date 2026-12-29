// Window, events, GL context on SDL3. See port.h.
#include <SDL3/SDL.h>
#include "gl_api.h"
#include "port.h"

void (*port_on_swap)();
void (*port_on_bucket)(const r_bucket_t *bucket);
void (*port_on_hide)();
port_control_t port_controls[PORT_CONTROLS];
bool port_controls_shown;
bool port_controls_in_shot;
port_situation_t port_situation;
extern Uint64 hidden_ns, frames;  // sdl_system.cpp
extern float sync_rate;
Uint64 fixed_step();
void pads_changed();      // sdl_gamepad.cpp
void vita_gl_open(int width, int height);  // vita.cpp
void vita_gl_swap(bool sync);

static SDL_Window *window;
static SDL_FingerID fingers[PORT_FINGERS];  // which finger of SDL has which number; 0: free
static SDL_GLContext context;
static float last_x, last_y;
static int view_width = 640, view_height = 480;
static SDL_AtomicInt refresh_rate;  // thousandths of a picture in a second; Android tells it on a thread of its own
static int asked_interval = -1;            // for the context; -1: not yet
static int swap_interval;                  // what it has
static bool placed;                        // the window has the size that the engine wants; before that its size is nothing to follow

// SDL scan code -> number of the key on the PC keyboard, set 1; 0x80 stands for the prefix 0xe0
static const struct { short sdl; unsigned char pc; } keys[] = {
	{ SDL_SCANCODE_ESCAPE, 0x01 }, { SDL_SCANCODE_1, 0x02 }, { SDL_SCANCODE_2, 0x03 }, { SDL_SCANCODE_3, 0x04 }, { SDL_SCANCODE_4, 0x05 }, { SDL_SCANCODE_5, 0x06 },
	{ SDL_SCANCODE_6, 0x07 }, { SDL_SCANCODE_7, 0x08 }, { SDL_SCANCODE_8, 0x09 }, { SDL_SCANCODE_9, 0x0a }, { SDL_SCANCODE_0, 0x0b }, { SDL_SCANCODE_MINUS, 0x0c },
	{ SDL_SCANCODE_EQUALS, 0x0d }, { SDL_SCANCODE_BACKSPACE, 0x0e }, { SDL_SCANCODE_TAB, 0x0f }, { SDL_SCANCODE_Q, 0x10 }, { SDL_SCANCODE_W, 0x11 }, { SDL_SCANCODE_E, 0x12 },
	{ SDL_SCANCODE_R, 0x13 }, { SDL_SCANCODE_T, 0x14 }, { SDL_SCANCODE_Y, 0x15 }, { SDL_SCANCODE_U, 0x16 }, { SDL_SCANCODE_I, 0x17 }, { SDL_SCANCODE_O, 0x18 },
	{ SDL_SCANCODE_P, 0x19 }, { SDL_SCANCODE_LEFTBRACKET, 0x1a }, { SDL_SCANCODE_RIGHTBRACKET, 0x1b }, { SDL_SCANCODE_RETURN, 0x1c }, { SDL_SCANCODE_LCTRL, 0x1d },
	{ SDL_SCANCODE_A, 0x1e }, { SDL_SCANCODE_S, 0x1f }, { SDL_SCANCODE_D, 0x20 }, { SDL_SCANCODE_F, 0x21 }, { SDL_SCANCODE_G, 0x22 }, { SDL_SCANCODE_H, 0x23 },
	{ SDL_SCANCODE_J, 0x24 }, { SDL_SCANCODE_K, 0x25 }, { SDL_SCANCODE_L, 0x26 }, { SDL_SCANCODE_SEMICOLON, 0x27 }, { SDL_SCANCODE_APOSTROPHE, 0x28 }, { SDL_SCANCODE_GRAVE, 0x29 },
	{ SDL_SCANCODE_LSHIFT, 0x2a }, { SDL_SCANCODE_BACKSLASH, 0x2b }, { SDL_SCANCODE_NONUSHASH, 0x2b }, { SDL_SCANCODE_Z, 0x2c }, { SDL_SCANCODE_X, 0x2d }, { SDL_SCANCODE_C, 0x2e },
	{ SDL_SCANCODE_V, 0x2f }, { SDL_SCANCODE_B, 0x30 }, { SDL_SCANCODE_N, 0x31 }, { SDL_SCANCODE_M, 0x32 }, { SDL_SCANCODE_COMMA, 0x33 }, { SDL_SCANCODE_PERIOD, 0x34 },
	{ SDL_SCANCODE_SLASH, 0x35 }, { SDL_SCANCODE_RSHIFT, 0x36 }, { SDL_SCANCODE_KP_MULTIPLY, 0x37 }, { SDL_SCANCODE_LALT, 0x38 }, { SDL_SCANCODE_SPACE, 0x39 },
	{ SDL_SCANCODE_CAPSLOCK, 0x3a }, { SDL_SCANCODE_F1, 0x3b }, { SDL_SCANCODE_F2, 0x3c }, { SDL_SCANCODE_F3, 0x3d }, { SDL_SCANCODE_F4, 0x3e }, { SDL_SCANCODE_F5, 0x3f },
	{ SDL_SCANCODE_F6, 0x40 }, { SDL_SCANCODE_F7, 0x41 }, { SDL_SCANCODE_F8, 0x42 }, { SDL_SCANCODE_F9, 0x43 }, { SDL_SCANCODE_F10, 0x44 }, { SDL_SCANCODE_NUMLOCKCLEAR, 0x45 },
	{ SDL_SCANCODE_SCROLLLOCK, 0x46 }, { SDL_SCANCODE_KP_7, 0x47 }, { SDL_SCANCODE_KP_8, 0x48 }, { SDL_SCANCODE_KP_9, 0x49 }, { SDL_SCANCODE_KP_MINUS, 0x4a },
	{ SDL_SCANCODE_KP_4, 0x4b }, { SDL_SCANCODE_KP_5, 0x4c }, { SDL_SCANCODE_KP_6, 0x4d }, { SDL_SCANCODE_KP_PLUS, 0x4e }, { SDL_SCANCODE_KP_1, 0x4f }, { SDL_SCANCODE_KP_2, 0x50 },
	{ SDL_SCANCODE_KP_3, 0x51 }, { SDL_SCANCODE_KP_0, 0x52 }, { SDL_SCANCODE_KP_PERIOD, 0x53 }, { SDL_SCANCODE_NONUSBACKSLASH, 0x56 }, { SDL_SCANCODE_F11, 0x57 }, { SDL_SCANCODE_F12, 0x58 },
	{ SDL_SCANCODE_KP_ENTER, 0x9c }, { SDL_SCANCODE_RCTRL, 0x9d }, { SDL_SCANCODE_KP_DIVIDE, 0xb5 }, { SDL_SCANCODE_PRINTSCREEN, 0xb7 }, { SDL_SCANCODE_RALT, 0xb8 },
	{ SDL_SCANCODE_PAUSE, 0xc5 }, { SDL_SCANCODE_HOME, 0xc7 }, { SDL_SCANCODE_UP, 0xc8 }, { SDL_SCANCODE_PAGEUP, 0xc9 }, { SDL_SCANCODE_LEFT, 0xcb }, { SDL_SCANCODE_RIGHT, 0xcd },
	{ SDL_SCANCODE_END, 0xcf }, { SDL_SCANCODE_DOWN, 0xd0 }, { SDL_SCANCODE_PAGEDOWN, 0xd1 }, { SDL_SCANCODE_INSERT, 0xd2 }, { SDL_SCANCODE_DELETE, 0xd3 },
	{ SDL_SCANCODE_LGUI, 0xdb }, { SDL_SCANCODE_RGUI, 0xdc }, { SDL_SCANCODE_APPLICATION, 0xdd }, { SDL_SCANCODE_AC_BACK, 0x01 },
};

static char character(const SDL_KeyboardEvent &k)
{
	if (k.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT))
		return 0;
	if (k.scancode >= SDL_SCANCODE_KP_1 && k.scancode <= SDL_SCANCODE_KP_9)
		return k.mod & SDL_KMOD_NUM ? (char)('1' + k.scancode - SDL_SCANCODE_KP_1) : 0;
	switch (k.scancode) {
	case SDL_SCANCODE_KP_0: return k.mod & SDL_KMOD_NUM ? '0' : 0;
	case SDL_SCANCODE_KP_PERIOD: return k.mod & SDL_KMOD_NUM ? '.' : 0;
	case SDL_SCANCODE_KP_DIVIDE: return '/';
	case SDL_SCANCODE_KP_MULTIPLY: return '*';
	case SDL_SCANCODE_KP_MINUS: return '-';
	case SDL_SCANCODE_KP_PLUS: return '+';
	case SDL_SCANCODE_KP_ENTER: return '\r';
	case SDL_SCANCODE_DELETE: return 0;
	default: break;
	}
	SDL_Keycode c = SDL_GetKeyFromScancode(k.scancode, k.mod, false);
	return c < 0x100 ? (char)c : 0;
}

void port_view_size(int width, int height)
{
	view_width = width;
	view_height = height;
}

void port_window_size(int *width, int *height)
{
	*width = view_width;
	*height = view_height;
	if (window)
		SDL_GetWindowSizeInPixels(window, width, height);
}

void port_edges(float *x, float *y)
{
	float wide = (float)(view_width * 3) / (float)(view_height * 4);
	*x = SDL_max(wide, 1.0f);
	*y = SDL_max(1.0f / wide, 1.0f);
}

bool (*port_mind)(class entity_t *e, unsigned int *v);
void (*port_reach)(const vec3_t &pos, float *right, float *left);

float port_menu_angle(float fov)
{
	float x, y;
	port_edges(&x, &y);
	x = SDL_max(x, (float)view_height / (float)view_width);
	return x == 1.0f ? fov : SDL_atanf(SDL_tanf(fov * (SDL_PI_F / 360.0f)) * x) * (360.0f / SDL_PI_F);
}

float port_widescreen, port_widescreen_try = -1.0f;

float port_camera_angle(float fov)
{
	float x, y;
	port_edges(&x, &y);
	x = 1.0f + SDL_clamp(port_widescreen_try >= 0.0f ? port_widescreen_try : port_widescreen, 0.0f, 1.0f) * (x - 1.0f);
	return x == 1.0f ? fov : SDL_atanf(SDL_tanf(fov * (SDL_PI_F / 360.0f)) * x) * (360.0f / SDL_PI_F);
}

const char *port_menu_label(const char *key, const char *text)
{
	static const char *const own[][2] = { { "i_resolution", "RENDER SCALE" }, { "i_gfx_driver", "WIDESCREEN VIEW" }, { "i_gfx_renderer", "VSYNC" }, { "i_tex_quality", "FRAME LIMIT" } };
	for (const auto &o : own)
		if (!SDL_strcmp(key, o[0]))
			return o[1];
	return text;
}

int port_next_scale(int percent)
{
#if defined(__ANDROID__) || defined(__vita__)
	return percent < 25 || percent >= 100 ? 25 : percent / 10 * 10 + 10;
#else
	return percent >= 200 || percent < 25 ? 25 : percent >= 150 ? 200 : percent >= 100 ? 150 : percent / 10 * 10 + 10;
#endif
}

int port_next_rate(int rate)
{
	static const int rates[] = { 30, 60, 90, 120, 144, 165, 240 };
	for (int r : rates)
		if (r > rate)
			return r;
	return 0;
}

static void set_refresh(float rate) { SDL_SetAtomicInt(&refresh_rate, rate >= 20.0f ? (int)(rate * 1000.0f + 0.5f) : 60000); }

static void read_refresh_rate()
{
#ifndef __ANDROID__
	const SDL_DisplayMode *m = window ? SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window)) : 0;
	set_refresh(m ? m->refresh_rate : 0.0f);
#endif
}

#ifdef __ANDROID__
void port_screen_changed(float rate) { set_refresh(rate); }  // android.cpp; SDL learns of a new rate only together with a new size
#endif

// SDL stops the thread of the engine while an Android app is in the background, and tells it here before and after.
static bool SDLCALL hidden(void *, SDL_Event *s)
{
	static Uint64 since;
	if (s->type == SDL_EVENT_DID_ENTER_BACKGROUND) {
		port_drawn();
		port_gl_release();  // SDL keeps the context of this thread for later
		since = SDL_GetTicksNS();
		if (port_on_hide)
			port_on_hide();
	} else if (s->type == SDL_EVENT_WILL_ENTER_FOREGROUND)
		hidden_ns += SDL_GetTicksNS() - since;
	return true;
}

static bool finger(port_event_t *e, const SDL_TouchFingerEvent &f)
{
	int i, w, h;
	for (i = 0; i < PORT_FINGERS && fingers[i] != f.fingerID; i++);
	if (f.type == SDL_EVENT_FINGER_DOWN && i == PORT_FINGERS)
		for (i = 0; i < PORT_FINGERS && fingers[i]; i++);
	if (i == PORT_FINGERS)
		return false;
	bool up = f.type == SDL_EVENT_FINGER_UP || f.type == SDL_EVENT_FINGER_CANCELED;
	fingers[i] = up ? 0 : f.fingerID;
	e->type = up ? PE_FINGER_UP : f.type == SDL_EVENT_FINGER_DOWN ? PE_FINGER_DOWN : PE_FINGER_MOVE;
	e->code = i;
	port_window_size(&w, &h);
	e->x = (int)(f.x * w);
	e->y = (int)(f.y * h);
	return true;
}

bool port_touch_first()
{
#ifdef __ANDROID__
	return true;
#else
	return SDL_getenv("DUKEMP_TOUCH") != 0;  // tests
#endif
}

bool port_has_touch()
{
	int n = 0;
	if (port_touch_first())
		return true;
	SDL_free(SDL_GetTouchDevices(&n));
	return n > 0;
}

void port_finger_area(int *x, int *y, int *width, int *height)
{
	SDL_Rect r;
	float scale = window ? SDL_GetWindowPixelDensity(window) : 1.0f;
	if (!window || !SDL_GetWindowSafeArea(window, &r))
		r = { 0, 0, view_width, view_height };
	*x = (int)(r.x * scale);
	*y = (int)(r.y * scale);
	*width = (int)(r.w * scale);
	*height = (int)(r.h * scale);
}

static void get_rect(port_event_t *e)
{
	read_refresh_rate();
	port_window_size(&e->dx, &e->dy);
}

bool port_next_event(port_event_t *e)
{
	SDL_Event s;
	SDL_Keymod mod;

	if (!SDL_WasInit(SDL_INIT_VIDEO))
		return false;
	while (SDL_PollEvent(&s)) {
		SDL_zerop(e);
		mod = SDL_GetModState();
		e->shift = (mod & SDL_KMOD_SHIFT) != 0;
		e->ctrl = (mod & SDL_KMOD_CTRL) != 0;
		e->alt = (mod & SDL_KMOD_LALT) != 0;
		switch (s.type) {
		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP:
			for (size_t i = 0; i < SDL_arraysize(keys); i++)
				if (keys[i].sdl == s.key.scancode)
					e->code = keys[i].pc;
			if (!e->code)
				continue;
			e->type = s.type == SDL_EVENT_KEY_DOWN ? PE_KEY_DOWN : PE_KEY_UP;
			e->repeat = s.key.repeat;
			if (e->type == PE_KEY_DOWN)
				e->text[0] = character(s.key);
			return true;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
			if (s.button.button > 8)
				continue;
			e->type = s.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? PE_BUTTON_DOWN : PE_BUTTON_UP;
			e->code = s.button.button - 1;
			return true;
		case SDL_EVENT_MOUSE_MOTION: {
			float scale = SDL_GetWindowPixelDensity(window);
			e->type = PE_POINTER;
			e->x = SDL_clamp((int)(s.motion.x * scale), 0, view_width - 1);
			e->y = SDL_clamp((int)(s.motion.y * scale), 0, view_height - 1);
			last_x += s.motion.xrel;  // the engine takes whole steps: the rest is kept
			last_y += s.motion.yrel;
			e->dx = (int)last_x;
			e->dy = (int)last_y;
			last_x -= e->dx;
			last_y -= e->dy;
			return true;
		}
		case SDL_EVENT_MOUSE_WHEEL:
			if (s.wheel.y == 0)
				continue;
			e->type = PE_WHEEL;
			e->code = s.wheel.y > 0 ? 1 : -1;
			return true;
		case SDL_EVENT_WINDOW_FOCUS_GAINED: e->type = PE_FOCUS; return true;
		case SDL_EVENT_WINDOW_FOCUS_LOST: e->type = PE_BLUR; return true;
		case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
		case SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED:
		case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
			if (!placed)
				break;
			e->type = PE_RECT;
			get_rect(e);
			return true;
		case SDL_EVENT_QUIT: e->type = PE_CLOSE; return true;
		case SDL_EVENT_FINGER_DOWN:
		case SDL_EVENT_FINGER_MOTION:
		case SDL_EVENT_FINGER_UP:
		case SDL_EVENT_FINGER_CANCELED:
			if (finger(e, s.tfinger))
				return true;
			continue;
		case SDL_EVENT_GAMEPAD_ADDED:
		case SDL_EVENT_GAMEPAD_REMOVED:
			pads_changed();
			continue;
		case SDL_EVENT_RENDER_DEVICE_RESET:  // Android took the context away in the background; SDL has made another
			context = SDL_GL_GetCurrentContext();
			e->type = PE_RESTORE;
			return true;
		}
	}
	return false;
}

// Which OpenGL is a matter of the driver, not of the system: a Raspberry Pi has ES 3.1 but no more than 3.1 of the other, small consoles have nothing but ES, and
// old phones only ES 2.0. render.cpp looks at what it got and works with all three. DUKEMP_GL: only this one, "core", "es3" or "es2".
static SDL_Window *open_window(const char *title)
{
#ifdef __vita__
	SDL_SetHint(SDL_HINT_VITA_ENABLE_BACK_TOUCH, "0");
	return SDL_CreateWindow(title, 960, 544, SDL_WINDOW_FULLSCREEN);  // without OpenGL of SDL
#else
	static const struct { const char *name; int profile, major, minor; } kinds[] = {
#ifndef __ANDROID__
		{ "core", SDL_GL_CONTEXT_PROFILE_CORE, 3, 3 },
#endif
		{ "es3", SDL_GL_CONTEXT_PROFILE_ES, 3, 0 },
		{ "es2", SDL_GL_CONTEXT_PROFILE_ES, 2, 0 },
	};
	const char *only = SDL_getenv("DUKEMP_GL");
	for (size_t i = 0; i < SDL_arraysize(kinds); i++) {
		bool last = i + 1 == SDL_arraysize(kinds) || only && !SDL_strcmp(only, kinds[i].name);
		if (only && !last)
			continue;
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, kinds[i].profile);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, kinds[i].major);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, kinds[i].minor);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
		SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, kinds[i].major == 2 ? 16 : 24);  // used with OpenGL ES, see open_frame in render.cpp
		SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, kinds[i].major == 2 ? 0 : 8);
		SDL_Window *w = SDL_CreateWindow(title, 640, 480, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
		if (last || w && (context = SDL_GL_CreateContext(w)) != 0)
			return w;
		SDL_Log("no OpenGL %d.%d (%s): %s", kinds[i].major, kinds[i].minor, kinds[i].name, SDL_GetError());
		if (w)
			SDL_DestroyWindow(w);  // SDL takes another driver for the next one
	}
	return 0;
#endif
}

HWND__ *port_window_open(const char *title)
{
	SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");         // engine/touch.cpp decides when a finger is the pointer
	SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");  // Back is the key Escape
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");  // else a window that can be resized lets Android turn it upright
	bool first = !SDL_WasInit(SDL_INIT_VIDEO);
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
		SDL_Log("SDL video: %s", SDL_GetError());
		return 0;
	}
	if (first)
		SDL_AddEventWatch(hidden, 0);
	if (!window) {
		window = open_window(title);
		placed = false;
		if (!window)
			SDL_Log("window: %s", SDL_GetError());
		SDL_HideCursor();  // over the window only. The original gives it a pointer without a single dot (cursor 1 of prism3d.exe) and draws its own in the menus
#if !defined(_WIN32) && !defined(__ANDROID__)  // these take the icon out of the program
		char path[2048];
		const char *base = SDL_GetBasePath();
		SDL_snprintf(path, sizeof(path), "%sdukemp.png", base ? base : "");
		SDL_Surface *icon = window ? SDL_LoadPNG(path) : 0;
		if (icon)
			SDL_SetWindowIcon(window, icon);
		SDL_DestroySurface(icon);
#endif
	}
	return (HWND__ *)window;
}

void port_window_close()
{
	port_gl_close();
	if (window)
		SDL_DestroyWindow(window);
	window = 0;
}

#if !defined(__ANDROID__) && !defined(__vita__)
// Without a desktop: the mode that the screen prefers. Some prefer 3840x2160 at 30 Hz over a cable that brings no more; then the largest of the same shape with 60
// pictures a second, and of its rates the lowest.
static const SDL_DisplayMode *find_mode()
{
	SDL_DisplayID display = SDL_GetDisplayForWindow(window);
	const SDL_DisplayMode *wanted = SDL_GetDesktopDisplayMode(display);
	static SDL_DisplayMode found;
	if (wanted && wanted->refresh_rate > 0.0f && wanted->refresh_rate < 49.0f) {
		int count = 0;
		SDL_DisplayMode **all = SDL_GetFullscreenDisplayModes(display, &count);
		SDL_zero(found);
		for (int i = 0; i < count; i++) {  // the largest first
			const SDL_DisplayMode &m = *all[i];
			if (m.refresh_rate >= 59.0f && m.w * wanted->h == m.h * wanted->w && (!found.w || m.w == found.w && m.refresh_rate < found.refresh_rate))
				found = m;
		}
		SDL_free(all);
		if (found.w)
			return &found;
	}
	return wanted;
}
#endif

void port_window_mode(int width, int height, bool fullscreen)
{
	if (!window)
		return;
	bool hide = SDL_GetHintBoolean("DUKEMP_HIDDEN", false);  // tests
#if defined(__ANDROID__) || defined(__vita__)
	fullscreen = true;
#else
	const char *size = SDL_getenv("DUKEMP_WINDOW");          // tests: WIDTHxHEIGHT without a border, in the place of the screen
	if (size) {
		SDL_sscanf(size, "%dx%d", &width, &height);
		SDL_SetWindowBordered(window, false);
	}
	fullscreen = fullscreen && !hide && !size;
	// Without a desktop (a Raspberry Pi in text mode, handhelds) SDL takes the mode that is next to the size of the window, 640x480, unless it is told one
	if (fullscreen && !SDL_strcmp(SDL_GetCurrentVideoDriver(), "kmsdrm"))
		SDL_SetWindowFullscreenMode(window, find_mode());
#endif
	SDL_SetWindowFullscreen(window, fullscreen);
	if (!fullscreen) {
		SDL_SetWindowSize(window, width, height);
		SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	}
	if (!hide)
		SDL_ShowWindow(window);
	SDL_SyncWindow(window);
	placed = true;
	read_refresh_rate();
}

void port_window_resize(int width, int height) { SDL_SetWindowSize(window, width, height); }

void port_screen_size(int *width, int *height)
{
	*width = 640;
	*height = 480;
	if (!SDL_WasInit(SDL_INIT_VIDEO))
		return;
	const SDL_DisplayMode *m = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
	if (m) {
		*width = m->w;
		*height = m->h;
	}
}

void port_pointer_grab(bool on)
{
	if (window)
		SDL_SetWindowRelativeMouseMode(window, on);
}

bool port_gl_open()
{
	if (!window)
		return false;
#ifdef __vita__
	int width, height;
	SDL_GetWindowSizeInPixels(window, &width, &height);
	vita_gl_open(width, height);
	return true;
#endif
	if (!context)
		context = SDL_GL_CreateContext(window);
	if (!context) {
		SDL_Log("GL: %s", SDL_GetError());
		return false;
	}
	asked_interval = -1;
	return true;
}

void port_gl_close()
{
	port_gl_stop();
	if (context)
		SDL_GL_DestroyContext(context);
	context = 0;
}

#ifdef __vita__
static void swap(int wait)
{
	port_trace_t trace("swap", PT_SHOW);
	vita_gl_swap(wait != 0);
}
#else
static void swap(int)
{
	port_trace_t trace("swap", PT_SHOW);
	// SDL's offscreen driver, for tests, shows nothing, and Mesa's V3D then collects the pictures of minutes until the memory of the chip is used up.
	static const bool hidden = !SDL_strcmp(SDL_GetCurrentVideoDriver(), "offscreen");
	static void (PORT_GL_CALL *flush)() = hidden ? (void (PORT_GL_CALL *)())SDL_GL_GetProcAddress("glFlush") : 0;
	if (flush)
		flush();
	SDL_GL_SwapWindow(window);
}
static void set_interval(int interval) { swap_interval = SDL_GL_SetSwapInterval(interval) ? interval : -1; }
#endif

void port_gl_swap(bool sync, float max_rate, void (*give)(void (*show)(int), int value))
{
	static bool synced;
	static Uint64 due;
	const int thousandths = SDL_GetAtomicInt(&refresh_rate);
	const float refresh = thousandths ? thousandths / 1000.0f : 60.0f;
	if (max_rate <= 0.0f || max_rate > refresh * 0.98f && sync)
		max_rate = refresh;
	max_rate = SDL_max(max_rate, 1.0f);
	// Every second picture of a screen of 120 for a limit of 60, and so on; if it does not divide the screen, the limit holds back and the screen still never
	// shows parts of two frames. Tests must not depend on the screen.
	float each = SDL_max(SDL_roundf(refresh / max_rate), 1.0f);
	if (SDL_fabsf(refresh / max_rate / each - 1.0f) > 0.02f)
		each = 1.0f;
	int interval = sync && !fixed_step() ? (int)each : 0;
#if defined(__ANDROID__) || defined(__vita__)
	interval = SDL_min(interval, max_rate < refresh ? 0 : 1);  // the system never tears a picture, and knows no more than 1
#endif
#ifdef __vita__
	synced = interval != 0;
#else
	if (interval != asked_interval) {
		asked_interval = interval;
		if (give)
			port_drawn();
		port_gl_do(set_interval, interval);
		synced = swap_interval == interval && interval;
	}
#endif
	float rate = synced ? refresh / interval : max_rate;
	sync_rate = synced ? rate : 0.0f;
	// The limit, for a driver that does not wait although it was asked to, a window that nobody sees, or no waiting at all. With waiting it is a little
	// above the rate of the screen, so it never holds back frames that keep step. DUKEMP_STEP: not faster than the clock, for the sake of the sounds.
	static const bool fast = port_talking() && fixed_step() || SDL_getenv("DUKEMP_FAST");  // tests and measurements: as fast as the computer can
	if (give)
		give(swap, synced);
	else
		port_gl_show(swap, synced);
	port_gl_shown(fast && !synced ? 0 : (Uint64)(1e9 / rate));
	frames++;
	if (fast) {
		port_gl_begin();
		return;
	}
	Uint64 now = SDL_GetTicksNS(), step = fixed_step();
	Uint64 least = step ? step * 1000 : (Uint64)(1e9 / (synced && rate <= max_rate * 1.02f ? rate * 1.01 : max_rate));
	due = SDL_max(due + least, now > least ? now - least : 0);
	if (due > now) {
		port_trace_t trace("limit", PT_SHOW);
		SDL_DelayPrecise(due - now);
	}
	port_gl_begin();
}

#ifndef __vita__  // vita.cpp
void *port_gl_proc(const char *name) { return (void *)SDL_GL_GetProcAddress(name); }
#endif
