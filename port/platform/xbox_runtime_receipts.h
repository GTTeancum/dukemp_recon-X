// Bounded self-owned native runtime telemetry. No game state is synthesized.
#ifndef DUKEMP_XBOX_RUNTIME_RECEIPTS_H
#define DUKEMP_XBOX_RUNTIME_RECEIPTS_H
void port_xbox_log_line(const char *line);
void port_xbox_gl1_note_draw(unsigned count, bool indexed);
void port_xbox_gl1_note_texture(bool subimage);
#endif
