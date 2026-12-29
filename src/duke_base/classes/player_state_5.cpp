// State 5 of the player: walks to a ladder. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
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
#include "game/gen/area_ladder_e.h"
#include "game/gen/game_track_base_e.h"

void player_state_5_t::enter(actor_player_e *p, int previous)
{
	p->request_main_anim(10);
	p->track_enabled = false;
	p->gravity_disabled = true;
	p->clear_movement(true);
}

void player_state_5_t::leave(actor_player_e *p, int next)
{
}

void player_state_5_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int ladder;
	if (p->target_ladder)
		ladder = p->target_ladder->uid;
	else
		ladder = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &p->walk_goal, sizeof(p->walk_goal));
	vfs_write(file, &ladder, sizeof(ladder));
}

void player_state_5_t::restore(actor_player_e *p, void *file)
{
	int version;
	int ladder;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &p->walk_goal, sizeof(p->walk_goal));
	vfs_read(file, &ladder, sizeof(ladder));
	spawn_search("s=%d?u=%d?t=%d?g=%d", p->sid, ladder, 0x20, 0x40);
	p->target_ladder = (area_ladder_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_5_t::think(actor_player_e *p)
{
	double dt = p->server->loc_tdelta;
	vec3_t pos(p->mass.r_position[0], 0.0f, p->mass.r_position[2]);
	update_slope_anims(p);
	p->set_height_scale(1.0f);
	vec3_t step;
	step = p->mass.c_rotation;
	ypr_2_cartes(&step, step);
	step *= p->get_player_cvar(0);
	step *= V_MIN(0.1f, dt);
	p->request_main_anim(3);
	float moved = (pos - (pos + step)).length_squared();
	if (moved >= (pos - p->walk_goal).length_squared()) {
		step = p->walk_goal - pos;
		if (p->field_c04 == 0) {
			p->request_main_anim(9);
			p->set_state(6);
		} else {
			p->request_main_anim(1);
			p->set_state(3);
		}
		p->mass.c_rotation = p->pre_walk_rotation;
		p->update_track();
		p->move_along_ground(step);
		if (p->current_track) {
			ypr_2_cartes(&step, p->mass.c_rotation);
			p->current_track->constrain_track_move(p, &step);
			p->current_track->turn_along_move(p, step);
		}
	} else {
		p->mass.c_rotation = p->walk_goal - p->get_world_pos();
		p->mass.c_rotation[1] = 0.0f;
		vec3_normalize(&p->mass.c_rotation);
		cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
		p->move_along_ground(step);
	}
}

void player_state_5_t::physics(actor_player_e *p)
{
}

void player_state_5_t::update_controls(actor_player_e *p)
{
	if (p->held_weapon)
		p->held_weapon->command &= ~WPF_FIRE;
	p->request_additive_anim(1);
}

void player_state_5_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (desc->is_forward_contact && (desc->entity->type & 2) && (desc->entity->type_user & 0x20) && p->mass.stop_matcher.validate(desc->entity))
		((actor_base_e *)desc->entity)->take_damage(0, 100000.0f, p->get_world_velocity(), p, p);
}
