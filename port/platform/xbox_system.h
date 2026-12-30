#ifndef DUKEMP_XBOX_SYSTEM_H
#define DUKEMP_XBOX_SYSTEM_H
// Actual native timer starts before module constructors or engine threads.
bool port_xbox_system_start();
// Call from the real presenter only, with observed refresh and sync outcome.
void port_xbox_frame_sync(float actual_refresh_hz, bool waited_for_screen);
// Engine's one-pointer opaque critical-section wrapper, backed by native locks.
void port_xbox_mutex_init(void **owned);
void port_xbox_mutex_delete(void **owned);
void port_xbox_mutex_enter(void *owned);
void port_xbox_mutex_leave(void *owned);
// Narrow existing core memory pool calls; no executable/protected mappings.
void *port_xbox_virtual_alloc(void *address, unsigned int bytes, int type, int protection);
bool port_xbox_virtual_free(void *address, unsigned int bytes, int type);
int port_xbox_last_error();
#endif
