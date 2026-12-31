// Actual fixed-function PBGL/NV2A display owner (only for Xbox).
#ifndef DUKEMP_XBOX_PBGL_DISPLAY_H
#define DUKEMP_XBOX_PBGL_DISPLAY_H
#include <stdint.h>
struct port_xbox_gl1_buffer_t {
    uint32_t address, width, height, pitch;
};
struct port_xbox_gl1_mode_t { int width, height, refresh; };
bool port_xbox_gl1_mode_next(port_xbox_gl1_mode_t *out, void **cursor);
bool port_xbox_gl1_live();
bool port_xbox_gl1_query_free_pages(uint32_t &out);
uint32_t port_xbox_gl1_free_pages();
bool port_xbox_gl1_open(int width, int height);
int port_xbox_gl1_init_result();
bool port_xbox_gl1_backbuffer(port_xbox_gl1_buffer_t *out);
bool port_xbox_gl1_present(bool sync);
void port_xbox_gl1_close();
#if defined(DUKEMP_XBOX_DUAL_COLOR_DIAG)
extern "C" bool port_xbox_gl1_dual_can_close(void);
#endif
#endif
