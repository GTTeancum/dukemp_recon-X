// Names: see the header.
#include "game/gen/ui_fade_image_e.h"
#include "game/gen/game_module_t.h"

ui_fade_image_e::ui_fade_image_e()
{
}

ui_fade_image_e::~ui_fade_image_e()
{
}

void ui_fade_image_e::set_fade_alpha(unsigned char alpha)
{
	char pml[256];
	sprintf(pml, "<IMG SRC=%s COLOR=%X%s XSCALE=STRETCH YSCALE=STRETCH>", fade_text, alpha, color);
	text.set(pml);
	on_view_changed(1);
}
