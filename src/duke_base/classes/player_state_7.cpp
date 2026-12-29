// State 7 of the player: walks into a teleporter. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/area_teleport_e.h"

void player_state_7_t::enter(actor_player_e *p, int previous)
{
	p->track_enabled = false;
	p->clear_movement(true);
	p->request_additive_anim(0);
	if (p->held_weapon)
		p->held_weapon->draw_enabled = false;
}

void player_state_7_t::leave(actor_player_e *p, int next)
{
	p->track_enabled = true;
	p->teleporter = 0;
}

void player_state_7_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int teleport;
	if (p->teleporter)
		teleport = p->teleporter->uid;
	else
		teleport = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &p->approach_point, sizeof(p->approach_point));
	vfs_write(file, &teleport, sizeof(teleport));
}

void player_state_7_t::restore(actor_player_e *p, void *file)
{
	int version;
	int teleport;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &p->approach_point, sizeof(p->approach_point));
	vfs_read(file, &teleport, sizeof(teleport));
	spawn_search("s=%d?u=%d?t=%d?g=%d", p->sid, teleport, 0x20, 0x80);
	p->teleporter = (area_teleport_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_7_t::think(actor_player_e *p)
{
	double dt = p->server->loc_tdelta;
	vec3_t step(0.0f, 0.0f, 0.0f);
	vec3_t pos(p->mass.r_position[0], 0.0f, p->mass.r_position[2]);
	update_slope_anims(p);
	p->set_height_scale(1.0f);
	ypr_2_cartes(&step, p->mass.c_rotation);
	step *= p->get_player_cvar(0);
	step *= V_MIN(0.1f, dt);
	if (p->teleporter && p->teleporter->effect_type == 0
		&& (pos - (pos + step)).length_squared() >= (pos - p->approach_point).length_squared()) {
		if (p->main_anim_state != 18)
			p->request_main_anim(18);
		p->clear_movement(true);
		p->input_bits = 0;
		if (p->main_anim_state == 18 && get_anim_time_left(p->model_inst, p->main_anims) <= 0.001f && p->teleporter) {
			p->teleporter->start_teleport(p);
			p->set_state(0);
		}
		step = p->approach_point - pos;
		p->move_along_ground(step);
	} else if (p->main_anim_state != 18) {
		p->mass.c_rotation = p->approach_point - pos;
		vec3_normalize(&p->mass.c_rotation);
		cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
		p->request_main_anim(3);
		p->move_along_ground(step);
	}
}

// The linker folded this copy with player_state_3_t::physics (0x835d0).
void player_state_7_t::physics(actor_player_e *p)
{
	if (p->get_player_cvar(22) <= 0.0f)
		p->apply_gravity();
}

// The linker folded this copy with player_state_4_t::touch (0x83da0).
void player_state_7_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (desc->is_forward_contact && (desc->entity->type & 2) && (desc->entity->type_user & 0x20) && p->mass.stop_matcher.validate(desc->entity))
		((actor_base_e *)desc->entity)->take_damage(0, 100000.0f, p->get_world_velocity(), p, p);
}

// The linker folded this copy with player_state_5_t::update_controls (0x87fa0).
void player_state_7_t::update_controls(actor_player_e *p)
{
	if (p->held_weapon)
		p->held_weapon->command &= ~WPF_FIRE;
	p->request_additive_anim(1);
}
