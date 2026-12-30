// Optional genuine USB boot-keyboard owner; standard engine key events.
#ifndef DUKEMP_XBOX_KEYBOARD_H
#define DUKEMP_XBOX_KEYBOARD_H
struct port_event_t;
void port_xbox_keyboard_start();
void port_xbox_keyboard_stop();
bool port_xbox_keyboard_event(port_event_t *event);
#endif
