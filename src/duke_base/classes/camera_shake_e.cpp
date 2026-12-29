// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/camera_shake_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static bool def_start_active = false;

evalue_def_t camera_shake_e::evd_start_active = { &entity_t::evd_run_visible, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(camera_shake_e, start_active), -1, -1, 0, ME_BOOL, 0 };

camera_shake_e::camera_shake_e()
{
	type |= 0x200000;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	start_active = def_start_active;
	shake_offset.set(0.0f, 0.0f, 0.0f);
	shake_rotation.set(0.0f, 0.0f, 0.0f);
}

camera_shake_e::~camera_shake_e()
{
	camera_shake_e::stop_shake();
}

void camera_shake_e::init()
{
	entity_t::init();
	active.send(sid, uid, start_active);
}

void camera_shake_e::start_shake()
{
	game_module->add_camera_shake(this);
}

void camera_shake_e::stop_shake()
{
	game_module->remove_camera_shake(this);
}
