#ifndef DUKEMP_XBOX_DXT_CODEC_H
#define DUKEMP_XBOX_DXT_CODEC_H
#include <stddef.h>
#include <stdint.h>
// BC1 opaque, BC2 four-bit alpha, BC3 smooth alpha; binary alpha uses
// BC3 with the original one-bit alpha threshold. No dimensions are reduced.
enum port_xbox_dxt_mode { PORT_XBOX_DXT1=1,PORT_XBOX_DXT3=3,PORT_XBOX_DXT5=5 };
struct port_xbox_dxt_input {unsigned components;bool bgr,opaque,binary_alpha;};
unsigned port_xbox_dxt_block_bytes(port_xbox_dxt_mode mode);
bool port_xbox_dxt_extent(unsigned w,unsigned h,port_xbox_dxt_mode mode,unsigned &blocks_x,unsigned &blocks_y,size_t &bytes);
// Exact whole original source chain and dedicated 4 KiB backing estimate.
// Only admit compression when it actually reduces physical page demand.
bool port_xbox_dxt_chain_budget(unsigned w,unsigned h,unsigned levels,port_xbox_dxt_mode mode,size_t &direct_bytes,size_t &compressed_bytes);
// Caller supplies a single block destination; no whole-image scratch or heap
// allocations. Nonmultiple-of-four edges repeat the last original texel.
bool port_xbox_dxt_encode_block(const port_xbox_dxt_input &layout,const unsigned char *pixels,
    unsigned w,unsigned h,unsigned block_x,unsigned block_y,port_xbox_dxt_mode mode,unsigned char *out);
// Replace the affected original texels in a previously compressed block.
// Uncovered texels are decoded from the existing block before re-encoding;
// mutable/dynamic source textures should prefer the original direct path.
bool port_xbox_dxt_patch_block(const port_xbox_dxt_input &layout,const unsigned char *pixels,
    unsigned texture_w,unsigned texture_h,unsigned x,unsigned y,unsigned w,unsigned h,
    unsigned block_x,unsigned block_y,port_xbox_dxt_mode mode,const unsigned char *old,unsigned char *out);
#endif
