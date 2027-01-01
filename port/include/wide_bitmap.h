// A picture of the 2D layer on a screen other than 4:3, for rend_sub_bitmap in src/prism3d/rend_cache.cpp (port/overlay.json). One that covers the layer from the left
// to the right edge (black, bars of films, noise of a television, console) goes on to the edges of the window; one that is repeated keeps its size.
#ifndef WIDE_BITMAP_H
#define WIDE_BITMAP_H
#include "port.h"

// false: on a window narrower than 4:3, what waits above or below the 4:3 part to slide in (bar of a boss, console) is not drawn
#if defined(DUKEMP_XBOX_TRUE_WIDESCREEN) && DUKEMP_XBOX_TRUE_WIDESCREEN
static bool wide_bitmap(rect_t &pos, rect_t &part, const c_item_t *item)
#else
static bool wide_bitmap(rect_t &pos, rect_t &part)
#endif
{
	float right, top;

	port_edges(&right, &top);
	if (top > 1.0f && (pos.b > 0.999f || pos.t < -0.999f))
		return false;
	if (pos.l < -0.999f && pos.r > 0.999f) {
#if defined(DUKEMP_XBOX_TRUE_WIDESCREEN) && DUKEMP_XBOX_TRUE_WIDESCREEN
        const float span=part.r-part.l;
        // Existing explicit source fade material; named, live shader item only.
        // No texture bytes or new resource lookup. Other nonrepeat art stays 4:3.
        static const char black[]="ui/shd_global/black_background.shd";
        const bool repeat=span>1.001f;
        const bool fill=right>1.0f && !repeat && span>0.0f &&
            item && (item->flags&0xc0u)==0x40u && // source CI_USED, not CI_ANON
            !strncmp(item->name,black,sizeof(black));
        if(right>1.0f && !repeat && !fill)return true;
        if(repeat||fill) {
#else
		if (part.r - part.l > 1.001f) {
#endif
			float more = (part.r - part.l) * (right - 1.0f) * 0.5f;
			part.l -= more;
			part.r += more;
		}
		pos.l *= right;
		pos.r *= right;
		if (pos.t > 0.999f)
			pos.t *= top;
		if (pos.b < -0.999f)
			pos.b *= top;
	}
	return true;
}

#endif
