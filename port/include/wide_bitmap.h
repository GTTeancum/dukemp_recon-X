// A picture of the 2D layer on a screen other than 4:3, for rend_sub_bitmap in src/prism3d/rend_cache.cpp (port/overlay.json). One that covers the layer from the left
// to the right edge (black, bars of films, noise of a television, console) goes on to the edges of the window; one that is repeated keeps its size.
#ifndef WIDE_BITMAP_H
#define WIDE_BITMAP_H
#include "port.h"

// false: on a window narrower than 4:3, what waits above or below the 4:3 part to slide in (bar of a boss, console) is not drawn
static bool wide_bitmap(rect_t &pos, rect_t &part)
{
	float right, top;

	port_edges(&right, &top);
	if (top > 1.0f && (pos.b > 0.999f || pos.t < -0.999f))
		return false;
	if (pos.l < -0.999f && pos.r > 0.999f) {
		if (part.r - part.l > 1.001f) {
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
