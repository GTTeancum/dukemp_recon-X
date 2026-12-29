// What the player can choose keys, buttons and places on the screen for: the impulses of input.cfg, and commands of the engine that had only a fixed
// key. All of them are bound with the triggers of the engine (bind_imp, bind_cmd) and kept in its config.cfg. engine/controls.cpp; docs/CONTROLS.md
#ifndef PORT_ACTIONS_H
#define PORT_ACTIONS_H

enum { AK_KEYS, AK_PAD };                                 // two kinds of triggers: keyboard and mouse, gamepad
struct port_action_t {
	const char *what;                                     // name of an impulse, or a command
	const char *title;                                    // text of the menu; @@name@@ is a text of the game
	bool impulse, always;                                 // always: a command that works in menus, too
};
enum { PL_ORIGINAL, PL_MODERN, PL_CUSTOM };               // what the buttons of a gamepad do
enum { PD_KEYS, PD_PAD, PD_TOUCH };                       // what the player has used last
enum { PT_STANDARD, PT_TABLET, PT_LARGE, PT_CUSTOM };     // sizes and places of the controls on the screen

// For the game, whose menu shows it all. The modules see each other's functions only through GetProcAddress, so this is a class of functions.
class port_input_t {
public:
	virtual int count() = 0;
	virtual const port_action_t *action(int i) = 0;
	virtual void triggers(int i, int kind, char *text, int size) = 0;  // their names, "" if there are none
	virtual const char *bind(int i, int code) = 0;        // what the menu says about it, "" if nothing has changed for others
	virtual bool clear(int i, int kind) = 0;              // false: this one has to stay

	// The next key, button or direction is not for the game but for the menu that asks for it
	virtual void capture(bool on) = 0;
	virtual int captured() = 0;                           // code of the trigger; 0: none yet, -1: the player does not want to (Escape)

	virtual void reset() = 0;                             // everything as in input.cfg
	virtual int layout() = 0;
	virtual void next_layout(int step) = 0;
	virtual int device() = 0;

	// Lists that are longer than the window. Whoever shows one says so in every frame; the wheel and a finger that moves along it give lines to go.
	virtual void list_here(float top, float bottom, float line) = 0;  // from the top edge of the menu, whose height is 480
	virtual int list_steps() = 0;                         // since the last call, down positive
	virtual void list_end() = 0;                          // it cannot go further that way: it stands still, and the next tap is one again

	// The controls on the screen, engine/touch.cpp
	virtual bool has_screen() = 0;                        // one for fingers
	virtual bool on_screen(int i) = 0;                    // the player has a button for this action
	virtual bool put_on_screen(int i, bool on) = 0;       // false: there is no room for more
	virtual int touch_preset() = 0;
	virtual void next_touch_preset(int step) = 0;
	virtual void reset_touch() = 0;
	virtual void edit_places() = 0;                       // opens the page for them, over the menu
};
extern port_input_t *port_input;                          // engine/modules.cpp
#endif
