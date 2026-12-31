#ifndef DUKEMP_XBOX_PBGL_DXT_H
#define DUKEMP_XBOX_PBGL_DXT_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
// Explicit port-owned compressed texture path; never advertises arbitrary
// unsupported desktop GL compressed APIs. Modes are hardware BC1/2/3.
#define DUKE_PBGL_DXT1 0x83f0u
#define DUKE_PBGL_DXT3 0x83f2u
#define DUKE_PBGL_DXT5 0x83f3u
// The actual compressed owner supplies old block bytes only for an update.
// The encoder writes exactly 8 or 16 bytes in the provided output.
typedef int (*duke_pbgl_dxt_block_fn)(void *,unsigned,unsigned,const unsigned char *,unsigned,unsigned char *);
unsigned duke_pbgl_dxt_begin(unsigned format,unsigned width,unsigned height,unsigned levels);
unsigned duke_pbgl_dxt_upload(unsigned level,unsigned width,unsigned height,duke_pbgl_dxt_block_fn encode,void *context);
unsigned duke_pbgl_dxt_update(unsigned level,unsigned x,unsigned y,unsigned width,unsigned height,duke_pbgl_dxt_block_fn encode,void *context);
// Current ordinary bound texture only; returns 0 when not a compressed owner.
unsigned duke_pbgl_dxt_info(unsigned level,unsigned out[6]);
#ifdef __cplusplus
}
#endif
#endif
