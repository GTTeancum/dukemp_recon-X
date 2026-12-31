#ifndef DUKEMP_XBOX_LIGHTMAP_H
#define DUKEMP_XBOX_LIGHTMAP_H
// Original process-lifetime scratch surface identity; bytes are committed
// on demand without relocating the reserved address.
extern "C" unsigned char *port_xbox_lightmap_surface(unsigned ow,unsigned oh,unsigned sw,unsigned sh,unsigned mips);
#endif
