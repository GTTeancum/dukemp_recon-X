// Between the parts of the engine that have to do with input: controls.cpp, touch.cpp, window.cpp, check.cpp and input.cpp
#ifndef PORT_ENGINE_CONTROLS_H
#define PORT_ENGINE_CONTROLS_H
#include "actions.h"

struct trigger_t;
struct inp_event_t;
struct inp_message_t;
struct port_event_t;

// controls.cpp
extern int port_device;                                   // PD_...
int port_action_find(const char *what);                   // -1: none
void port_action_press(int i, bool down);                 // from the screen
void port_controls_frame();
void port_executed(const char *name);
int port_unbound(int code, char *line, int size);
bool port_capture_event(const port_event_t &p);
bool port_capture_end();  // the player does not want to; false: nobody has asked
bool port_pad_moved(const inp_event_t *e, inp_message_t *m);
bool port_pad_button(trigger_t *t, bool down);
bool port_pad_tells(const trigger_t *t);
bool port_key_tells(const trigger_t *t);
bool port_list_shown();
bool port_list_at(float x, float y);                      // -1 to 1
float port_list_line();                                   // height, the window is 2
void port_list_move(int lines);

// touch.cpp
void port_touch(const port_event_t &p);
void port_touch_reset();
void port_touch_frame();
bool port_touch_has(int action);
bool port_touch_put(int action, bool on);
int port_touch_preset(int step);                          // PT_...
void port_touch_defaults();
void port_touch_list_end();
void port_touch_edit();
#endif
