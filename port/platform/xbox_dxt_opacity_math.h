#ifndef DUKEMP_XBOX_DXT_OPACITY_MATH_H
#define DUKEMP_XBOX_DXT_OPACITY_MATH_H
#include <stdint.h>
#include <stddef.h>
// Source metadata only. No pixel content is retained or returned.
struct port_dxt_opacity_t {uint16_t known,opaque;};
constexpr uint16_t port_dxt_opacity_complete=0x8000u;
// 0 unknown, 1 at least one nonopaque, 2 every supplied texel opaque.
static inline unsigned port_dxt_alpha_class(const unsigned char*data,size_t pixels,unsigned components){
    if(!data||!pixels||pixels>2048u*2048u||components!=4u)return 0;
    for(size_t i=0;i<pixels;++i)if(data[4u*i+3u]!=255u)return 1;
    return 2;
}
static inline uint16_t port_dxt_level_mask(unsigned levels){
    return levels&&levels<=12u?(uint16_t)((1u<<levels)-1u):0;
}
static inline bool port_dxt_opacity_update(port_dxt_opacity_t&state,unsigned level,unsigned levels,
        unsigned actual_mips,bool whole,unsigned cls){
    uint16_t mask=port_dxt_level_mask(levels);
    if(!mask||level>=levels||level>=actual_mips||actual_mips>levels||cls>2u)return false;
    uint16_t bit=(uint16_t)(1u<<level);
    bool was_opaque=(state.known&state.opaque&bit)!=0;
    state.known&=mask;state.opaque&=mask;
    state.known&=(uint16_t)~bit;state.opaque&=(uint16_t)~bit;
    if(cls==1u)state.known|=bit; // nonopaque texel is decisive even in a subrect
    else if(cls==2u&&(whole||was_opaque)){state.known|=bit;state.opaque|=bit;}
    // A partial opaque write to a previously nonopaque/unknown mip cannot
    // establish whole-mip opacity. Unknown input clears that level's proof.
    if(actual_mips==levels)state.known|=port_dxt_opacity_complete;
    return true;
}
static inline bool port_dxt_opacity_all(const port_dxt_opacity_t&state,unsigned levels){
    uint16_t mask=port_dxt_level_mask(levels);
    return mask&&(state.known&port_dxt_opacity_complete)&&
        (state.known&mask)==mask&&(state.opaque&mask)==mask;
}
#endif
