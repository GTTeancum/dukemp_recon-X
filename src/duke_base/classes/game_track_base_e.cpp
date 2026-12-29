// Names: see the header.
#include "game/gen/game_track_base_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const char *enum_camera_trans[] = { "Normal", (const char *)0, "Instant", (const char *)1, 0 };
static int def_camera_trans = 0;

evalue_def_t game_track_base_e::evd_camera_trans = { area_active_e::last_evalue_def(), "camera_trans", 0, &def_camera_trans, ET_ENUM, 0x0, sizeof(int), -1, offsetof(game_track_base_e, camera_trans), -1, -1, 0, ME_INT, (void *)enum_camera_trans };

game_track_base_e::game_track_base_e()
{
	type_user |= 1;
	camera_trans = def_camera_trans;
}

game_track_base_e::~game_track_base_e()
{
}
