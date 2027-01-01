#ifndef DUKE_DX8_DEPTH_PROFILE_H
#define DUKE_DX8_DEPTH_PROFILE_H
#include <stdint.h>
#if defined(DUKEMP_XBOX_DX8_D16_DEPTH) && DUKEMP_XBOX_DX8_D16_DEPTH && (!defined(DUKEMP_XBOX_DUAL_COLOR_720P) || !DUKEMP_XBOX_DUAL_COLOR_720P)
#error "D16 requires the exact dual720 owner profile"
#endif
/* Only the exact already-qualified linear 720p dual-color mode. */
typedef struct duke_depth720_layout_t {
    uint32_t pitch,logical_bytes,allocation_bytes,zmax,tile_flags,depth_bits,stencil_bits;
} duke_depth720_layout_t;
static inline int duke_depth720_layout(unsigned w,unsigned h,unsigned d16,duke_depth720_layout_t *out) {
    if(!out||w!=1280u||h!=720u||d16>1u)return 0;
    const uint32_t pitch=w*(d16?2u:4u),logical=pitch*h;
    const duke_depth720_layout_t q={pitch,logical,(logical+16383u)&~16383u,
        d16?65535u:16777215u,d16?0x80000001u:0x84000001u,d16?16u:24u,d16?0u:8u};
    *out=q;return 1;
}
/* Fixed Z16 has no stencil lane. Clamped scalar depth, same truncation as PBGL. */
static inline uint32_t duke_depth16_clear(double z) {
    if(!(z>=0.0))z=0.0;
    if(z>1.0)z=1.0;
    return (uint32_t)(z*65535.0);
}
#ifdef __cplusplus
extern "C" {
#endif
int duke_pbkit_depth_is_d16(void);
#ifdef __cplusplus
}
#endif
#endif
