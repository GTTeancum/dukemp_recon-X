// State 9 of the player: climbs onto an edge. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include <math.h>

void player_state_9_t::enter(actor_player_e *p, int previous)
{
	p->clear_movement(true);
	p->request_main_anim(16);
	p->gravity_disabled = false;
	p->play_event_sound(9, 0);
	climb_start = p->get_world_pos();
	phase_offset.set(0.0f, 0.0f, 0.0f);
	climb_phase = 0;
	if (p->edge_object && previous != 8 && (p->edge_object->type & 0x1000000))
		p->set_edge_constraint(p->edge_object);
}

void player_state_9_t::leave(actor_player_e *p, int next)
{
	p->set_edge_constraint(0);
}

void player_state_9_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int edge = -1;
	if (p->edge_object)
		edge = p->edge_object->uid;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &edge, sizeof(edge));
	vfs_write(file, &climb_start, sizeof(climb_start));
}

void player_state_9_t::restore(actor_player_e *p, void *file)
{
	int version;
	int edge;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &edge, sizeof(edge));
	vfs_read(file, &climb_start, sizeof(climb_start));
	spawn_search("s=%d?u=%d?t=%d", p->sid, edge, 1);
	p->edge_object = (object_e *)spawn_search_get();
	spawn_search_stop();
	p->mass.r_position = climb_start;
	p->set_transforms_dirty();
}

void player_state_9_t::think(actor_player_e *p)
{
	vec3_t move(0.0f, 0.0f, 0.0f);
	float up_height[4] = { 0.0f, 0.5022f, 0.5044f, 1.0001f };	// in parts of the height
	float up_time[4] = { 0.0f, 0.2777f, 0.4444f, 0.6944f };	// in parts of the animation
	float forward_length[2] = { 0.0f, 0.8879f };
	float forward_time[2] = { 0.6944f, 0.9166f };
	bool done = false;
	update_controls(p);
	update_slope_anims(p);
	p->set_height_scale(1.0f);
	p->clear_movement(true);
	if (p->main_anims[0] && p->main_anim_state == 16) {
		float t = (float)skmod_get_anim_parm(p->model_inst, p->main_anims[0], 1) - (float)skmod_get_anim_parm(p->model_inst, p->main_anims[0], 0);
		t = ((float)skmod_get_time() - (float)skmod_get_anim_parm(p->model_inst, p->main_anims[0], 0)) / t;
		if (climb_phase == 0) {
			int k = -1;
			for (int i = 0; i < 3 && k == -1; i++) {
				if (t >= up_time[i] && t <= up_time[i + 1])
					k = i;
			}
			if (k == -1) {
				move.set(0.0f, 1.0001f, 0.0f);
				done = true;
				climb_phase = 1;
			} else {
				float s = (t - up_time[k]) / (up_time[k + 1] - up_time[k]);
				s = 1.0f - ((float)cos(s * 3.1415927f) + 1.0f) * 0.5f;
				move.set(0.0f, (up_height[k + 1] - up_height[k]) * s + up_height[k], 0.0f);
			}
		} else if (climb_phase == 1) {
			int k = -1;
			for (int i = 0; i < 1 && k == -1; i++) {
				if (t >= forward_time[i] && t <= forward_time[i + 1])
					k = i;
			}
			if (k == -1) {
				move.set(0.0f, 0.0f, 0.8879f);
				if (get_anim_time_left(p->model_inst, p->main_anims) <= 0.0f)
					p->set_state(3);
			} else {
				float s = (t - forward_time[k]) / (forward_time[k + 1] - forward_time[k]);
				s = 1.0f - ((float)cos(s * 3.1415927f) + 1.0f) * 0.5f;
				move.set(0.0f, 0.0f, (forward_length[k + 1] - forward_length[k]) * s + forward_length[k]);
			}
			move.rotate(p->mass.c_rotation);
		}
		move *= p->mass.dimensions * 2.0f;
		p->set_delta(move - phase_offset);
		phase_offset = move;
		if (done)
			phase_offset.set(0.0f, 0.0f, 0.0f);
	}
}

void player_state_9_t::physics(actor_player_e *p)
{
}

void player_state_9_t::update_controls(actor_player_e *p)
{
	if (p->held_weapon)
		p->held_weapon->command &= ~WPF_FIRE;
	p->request_additive_anim(1);
}
