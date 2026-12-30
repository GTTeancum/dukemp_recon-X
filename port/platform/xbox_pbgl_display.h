// Actual fixed-function PBGL/NV2A display owner (only for Xbox).
#ifndef DUKEMP_XBOX_PBGL_DISPLAY_H
#define DUKEMP_XBOX_PBGL_DISPLAY_H
#include <stdint.h>
struct port_xbox_gl1_buffer_t {
    uint32_t address, width, height, pitch;
};
bool port_xbox_gl1_open(int width, int height);
int port_xbox_gl1_init_result();
bool port_xbox_gl1_backbuffer(port_xbox_gl1_buffer_t *out);
bool port_xbox_gl1_present(bool sync);
void port_xbox_gl1_close();
#endif
