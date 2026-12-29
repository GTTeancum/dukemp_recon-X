// The border between the engine and the system: everything the port needs from SDL3 goes through these functions. The side of the engine
// (src/, port/engine, port/functions) sees no header of SDL, the side of SDL (port/platform/sdl_*.cpp) none of the game.
#ifndef PORT_H
#define PORT_H
#include <stddef.h>

// Files (sdl_files.cpp). The game names its files relative to its folder. The port has two: the current folder, where it writes, and the
// folder with the data of the game (environment variable DUKEMP_DATA), which it only reads.
enum { PORT_READ, PORT_REPLACE, PORT_CHANGE };                                // CHANGE: a file of the data folder is copied first
const char *port_path(char *buf, size_t size, const char *name, int use);     // gives name itself or buf
bool port_list(const char *dir, void (*each)(void *user, const char *name), void *user);  // names of both folders, sorted; false: no such folder
void port_set_data(const char *dir);

// Clock and computer (sdl_system.cpp)
unsigned long long port_us();                                                  // the time an Android app spends in the background is left out
unsigned int port_ms();
extern unsigned int port_random;                                                // where rand() of the game is in its sequence, prelude.h
unsigned long long port_frame_us();                                            // at the beginning of a frame: port_us(), but even while the frames keep step with the screen
unsigned long long port_counter();
unsigned int port_counts_per_us();
const char *port_platform();
int port_ram_mb();
size_t port_block_size(void *p);                                              // of malloc

// Modules (modules.cpp). A handle is what HINSTANCE is in the original.
struct HINSTANCE__ *port_open_module(const char *name);                       // runs its static constructors once; 0: not in this program
extern "C" int port_main(int argc, char **argv);                              // WinMain, port/functions/winmain.cpp; called through GetProcAddress

// Window and events (sdl_window.cpp). Coordinates are pixels of the window, which are those of the picture that the engine draws.
enum port_event_type_t { PE_KEY_DOWN, PE_KEY_UP, PE_BUTTON_DOWN, PE_BUTTON_UP, PE_POINTER, PE_WHEEL, PE_FOCUS, PE_BLUR, PE_RECT, PE_CLOSE,
	PE_FINGER_DOWN, PE_FINGER_MOVE, PE_FINGER_UP, PE_RESTORE };
struct port_event_t {
	port_event_type_t type;
	int code;          // key: number of the PC keyboard (set 1, 0x80 added for the second block), as in DirectInput; button 0-2 left, middle, right; wheel 1 or -1;
	                   // finger from 0 to PORT_FINGERS - 1
	int repeat;
	int shift, ctrl, alt;
	char text[3];      // characters of the key
	int x, y;          // pointer, finger
	int dx, dy;        // pointer: way since the last event; PE_RECT: size
};
enum { PORT_FINGERS = 10 };
bool port_next_event(port_event_t *e);                                        // PE_RESTORE: the GL context was lost, there is a new one without contents
extern void (*port_on_hide)();                                                // called before an Android app stops in the background; it may be killed there
struct HWND__ *port_window_open(const char *title);
void port_window_close();
void port_window_mode(int width, int height, bool fullscreen);                // fullscreen: covers the screen as it is, without a change of its mode
void port_window_resize(int width, int height);                                // tests: as if the player had done it
void port_screen_size(int *width, int *height);
void port_pointer_grab(bool on);                                              // hidden and without borders
void port_window_size(int *width, int *height);                               // in pixels

// Other screens than 4:3, for which the game was made. The world is framed as in the original: the angle is that of the longer side. The 2D layer (menus, displays, text) is not stretched, it stands in the middle.
void port_view_size(int width, int height);                                   // size of the picture the engine draws
void port_edges(float *x, float *y);                                          // edges of the picture when those of its 4:3 part are at 1; one of them is 1
const char *port_menu_label(const char *key, const char *text);               // what the menu of the port says for a text of the game
int port_next_scale(int percent);                                             // the choices of the menu for r_scale
int port_next_rate(int rate);                                                 // the choices of the menu for r_maxfps
extern float port_widescreen;                                                 // r_widescreen, 0 to 1
extern float port_widescreen_try;                                             // the same while the menu tries another one, which is not kept yet; -1: none
float port_camera_angle(float fov);                                           // of the longer side, for the world: more than fov on a wide screen if port_widescreen is not 0; degrees
float port_menu_angle(float fov);                                             // of the longer side, for models that belong to the 2D layer: they keep their place in its 4:3 part; degrees
class vec3_t;
extern bool (*port_mind)(class entity_t *e, unsigned int *v);                                              // tests: health, state and animation of a figure; set by include/play_report.h
extern void (*port_reach)(const vec3_t &pos, float *right, float *left);                            // tests: how far a shot flies to the sides; set by include/play_report.h
bool port_gl_open();
void port_gl_close();
void port_gl_swap(bool sync, float max_rate, void (*give)(void (*show)(int), int value) = 0);  // give: has port_gl_show called later
                                                                             // sync: waits for the screen; max_rate: frames in a second, 0: as the screen
extern void (*port_on_swap)();                                                // tests: called when a picture is complete
class r_bucket_t;
extern void (*port_on_bucket)(const r_bucket_t *bucket);                      // tests: called for all that is drawn, in its order
void *port_gl_proc(const char *name);
void port_pass_begin();                                                       // the engine draws, and nothing of the game moves until port_pass_end (functions/rend_fog.cpp)
void port_pass_end();
// render_batch.h: what the engine has given away to be drawn
struct port_batches_t {                                                       // all 0 without the renderer
	void (*own)();                                                            // waits until all of it is drawn
	bool (*left)();                                                           // is there something that is not drawn yet?
	void (*scene)(bool begins);                                               // the engine chooses what is seen of a world
	void (*flush)(bool begins);
};
extern port_batches_t port_batches;
inline void port_drawn() { if (port_batches.own) port_batches.own(); }
extern unsigned int port_batch_number, port_batch_drawn;                      // of the one that takes what is drawn now, and of the last that is drawn
extern bool port_points_stay;                                                 // the points of the last model are where they stay (include/skinning.h)
class matrix_t;
class light_e;
class sinst_t;
class r_proto_t;
class rpacket_t;
struct port_fog_t {
	int mode;
	float density;
	unsigned long color;
};
struct port_lamps_t {                                                         // copies of the lamps for one instruction of a shader
	port_lamps_t *next;
	const sinst_t *inst;
	int count;
	light_e **lamp;
};
struct port_drawing_t {                                                       // while a batch is drawn; camera 0: the way of the original, which asks the engine
	const matrix_t *camera;
	const port_fog_t *fog;
	const port_lamps_t *lamps;
};
extern port_drawing_t port_drawing;
// store.cpp: what the engine writes to files
void port_store_begin();                                                      // from now on it may be collected
bool port_store_end();                                                        // false: something since then could not be written
void port_store_flush();                                                      // before anything else is done with a file
long port_store_write(int fd, const void *data, unsigned int size);
// gl_queue.cpp: the calls of OpenGL are made later, on some devices by a thread of their own
void port_gl_do(void (*f)(int), int value);                                  // calls f where the context is, and waits
void port_gl_show(void (*f)(int), int value);                                // the same for the end of a picture, does not wait
void port_gl_shown(unsigned long long period);                               // the engine: waits for it, if there is time
bool port_gl_hold();                                                         // the engine: another thread may use OpenGL from now on, in its place
void port_gl_begin();                                                       // the engine: its next frame begins now
void port_gl_release();                                                      // the context is again that of the caller, until the next call of OpenGL
void port_gl_stop();

// Controls on the screen for fingers: engine/touch.cpp works them, render.cpp draws them over the finished picture
struct port_control_t {
	float x, y, r;               // circle in pixels of the window
	const float (*lines)[4];     // picture: x, y, x, y from -1 to 1, up positive
	int line_count;              // up to PORT_LINES
	bool down;
	float alpha;                 // 0: is not there
	float shade;                 // not 0: no control, but a dark ground of this strength
};
enum { PORT_CONTROLS = 33, PORT_LINES = 12 };
extern port_control_t port_controls[PORT_CONTROLS];
extern bool port_controls_shown;
extern bool port_controls_in_shot;                                            // tests: port_on_swap sees them, too
bool port_has_touch();                                                        // a screen for fingers
bool port_touch_first();                                                      // and that is what the device is made for: a phone, a tablet
void port_finger_area(int *x, int *y, int *width, int *height);               // of the window, without the holes for cameras

// What the player can do now: include/touch_situation.h asks the game once in a frame, engine/touch.cpp shows the controls for it
enum port_offer_t { PO_PAD = 1, PO_JUMP = 2, PO_FIRE = 4, PO_KICK = 8, PO_USE = 0x10, PO_BOMB = 0x20, PO_WEAPON = 0x40, PO_LOOK = 0x80, PO_GO = 0x100, PO_MENU = 0x200 };
enum port_use_t { PU_HAND, PU_WAY, PU_LADDER_UP, PU_LADDER_DOWN };             // the last one is the impulse down, the others are up
struct port_situation_t {
	unsigned int frame;          // counts the frames of the game
	int offer;                   // port_offer_t
	port_use_t use;
	bool skip;                   // PO_GO: skips a film; otherwise it ends the view of a camera
	bool jetpack;                // PO_JUMP throws it away
	bool paused;                 // the player has stopped the game: PO_GO lets it go on
	bool menu;                   // the menu is open
	bool over_game;              // and closing it goes back to a game
	const void *group;           // the line of the main menu that is open under the pointer, as NEW GAME with EASY, NORMAL, HARD in its place; 0: none
	int weapon, weapons;         // number in the hand, and a bit for each that can be chosen
	int state;                   // of the player, -1: there is none; for the tests
};
extern port_situation_t port_situation;

// Tests (talk.cpp): port/tests/play.py works the program through its standard input and output, see talk() in engine/check.cpp
bool port_talking();                                                          // the environment variable DUKEMP_TALK is set
bool port_talk_read(char *line, int size);                                    // waits for a line; false: there will be none
void port_say(const char *format, ...);                                       // a line of an answer
void port_note(const char *format, ...);                                      // a line that is kept until port_say_notes
void port_say_notes();
extern void (*port_ask)(const char *what);                                    // a question to the game; include/play_report.h

// Timelines of the threads (trace.cpp): on only with the environment variable DUKEMP_TRACE, the name of the file
enum port_trace_kind_t { PT_WORK, PT_WAIT, PT_SHOW, PT_IDLE, PT_NUMBER };      // WAIT: for another thread; SHOW: for the screen or the clock; IDLE: nothing to do
extern bool port_plain;  // DUKEMP_PLAIN=1: without the short ways for levels, lamps and models, to compare them with those of the original
extern bool port_compare;  // DUKEMP_CHECK=1: where a short way of the engine's work was taken, the way of the original is gone as well and the answers are compared
void port_compared(const char *what, bool same);  // counts; on stderr: the first differences, and at the end how many there were
extern bool port_trace_on;
void port_trace_start();
void port_trace_save();
void port_trace_thread(const char *name);                                     // of the thread that calls
void port_trace_frame();                                                      // once in each frame of a thread
void port_trace_begin(const char *name, int kind, int value);                 // only if port_trace_on
void port_trace_end();
void port_trace_count(const char *name, int value);
struct port_trace_t {                                                          // from here to the end of the block
	bool on;
	port_trace_t(const char *name, int kind = PT_WORK, int value = 0) : on(port_trace_on) { if (on) port_trace_begin(name, kind, value); }
	~port_trace_t() { if (on) port_trace_end(); }
};

// speed.cpp: how fast the game is, for the log. Each sum has one thread that adds to it; the last four are microseconds.
enum port_sum_t { PORT_DRAWS, PORT_CORNERS, PORT_TEXTURES, PORT_DRAWN, PORT_SHOWN, PORT_FOR_GL, PORT_FOR_MODELS, PORT_SUMS };
extern unsigned int port_sums[PORT_SUMS];
void port_speed_thread(const char *name);
bool port_speed(char (*text)[256]);

// Work beside the engine's thread (aside.cpp)
bool port_threads(int cores);                                                 // this device has so many, and the engine alone is too slow for it (gl_queue.cpp)
void port_aside_start();
extern unsigned int (*port_work)(void (*f)(void *), void *arg, const char *name);  // 0: there is no thread for it. Gives the job a number; one after the other
extern bool (*port_work_over)(unsigned int job);
extern void (*port_work_wait)(unsigned int job);
extern void (*port_aside)(void (*work)());                                    // the same for Granny: from here to port_aside_wait it belongs to the other thread
extern void (*port_aside_wait)();                                             // for the end of the work, if port_aside_busy
extern bool port_aside_busy;                                                  // only the engine's thread reads and writes it

// Sound (sdl_sound.cpp): sounds, and voices that play them with a volume for each side. They belong to a thread of their own, which also decodes them; nothing
// here waits for it. A frame has one sample of each channel.
struct port_sound_t;
struct port_voice_t;
const char *port_sound_open(int rate);                                        // 0, or the error
void port_sound_close();                                                      // deletes the sounds and voices
void port_sound_silence(bool on);                                             // from any thread; the voices go on unheard
const char *port_sound_driver();
port_sound_t *port_sound_new(const void *file, int size);                     // Ogg Vorbis or .wav; copies the file; 0: neither, or damaged
void port_sound_delete(port_sound_t *s);                                      // its voices may go on
port_voice_t *port_voice_new(port_sound_t *s);                                // the sound is decoded once and kept
port_voice_t *port_voice_stream(port_sound_t *s, bool loop);                  // decoded while it plays, but for a loop that is not long
void port_voice_delete(port_voice_t *v);
void port_voice_play(port_voice_t *v, bool on, bool loop);                    // off and on again goes on at the same place
bool port_voice_playing(port_voice_t *v);
extern bool port_sounds_short;                                                  // for tests: no sound lasts
void port_voice_gain(port_voice_t *v, float left, float right);
void port_voice_rate(port_voice_t *v, float rate);                            // frames per second
void port_voice_seek(port_voice_t *v, int position);
void port_voice_info(port_voice_t *v, int *rate, int *frames, int *position);

// Gamepads (sdl_gamepad.cpp)
enum { PORT_PADS = 10 };
struct port_pad_t { float x, y, z, rx, ry, triggers[2]; int right, down; unsigned int buttons; };  // -1 to 1, down and right positive; z: both triggers, left - right
void port_pads_open();
int port_pads_count();                                                        // changes when one comes or goes
void port_pads_close();
const char *port_pad_name(int i);
void port_pad_read(int i, port_pad_t *p);
bool port_pad_can_rumble(int i);
void port_pad_rumble(int i, float strength);
void port_pad_title(int i, int control, char *text, int size);                 // what stands on it: ten buttons, left stick (left, right, up, down), two triggers, cross, right stick
void port_pad_test(float x, float y, float rx, float ry, int buttons);                            // tests, with DUKEMP_TEST_PAD; 0x400, 0x800: the triggers; 0x1000 and on: the cross up, down, left, right

// Drawing (port/functions)
extern const float (*port_frustum)[4];                                       // the six planes of the view, valid after rend_sphere_visible: for loops over many spheres

#endif
