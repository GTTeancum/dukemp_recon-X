// State 11 of the player: uses a switch or an item. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/activated_item_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/area_switch_e.h"
#include "game/gen/game_track_base_e.h"
#include "game/gen/actor_weap_base_e.h"

void player_state_11_t::enter(actor_player_e *p, int previous)
{
	p->clear_movement(true);
	activated_target = false;
	if (p->use_target) {
		vec3_t pos = p->use_target->get_world_pos();
		pos[1] = 0.0f;
		if (p->current_track)
			p->current_track->project_point_to_track(&pos);
		p->walk_goal = pos;
		vec3_t dir;
		dir = p->walk_goal - p->get_world_pos();
		dir[1] = 0.0f;
		if (dir.length() > 5.0f) {
			vec3_normalize(&dir);
			cartes_2_ypr(&p->mass.c_rotation, dir);
		}
		p->request_additive_anim(1);
	}
}

// The linker folded this copy with player_state_0_t::leave (0xee2f0).
void player_state_11_t::leave(actor_player_e *p, int next)
{
}

void player_state_11_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int target;
	if (p->use_target)
		target = p->use_target->uid;
	else
		target = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &p->walk_goal, sizeof(p->walk_goal));
	vfs_write(file, &target, sizeof(target));
}

void player_state_11_t::restore(actor_player_e *p, void *file)
{
	int version;
	int target;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &p->walk_goal, sizeof(p->walk_goal));
	vfs_read(file, &target, sizeof(target));
	spawn_search("s=%d?u=%d", p->sid, target);
	p->use_target = (object_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_11_t::think(actor_player_e *p)
{
	double dt = p->server->loc_tdelta;
	vec3_t pos(p->get_world_pos()[0], 0.0f, p->get_world_pos()[2]);
	area_switch_e *button = 0;
	activated_item_e *item = 0;
	update_controls(p);
	update_slope_anims(p);
	p->set_height_scale(1.0f);
	p->show_hint_arrow(p->use_target);
	if (!activated_target && p->additive_state != 6 && p->additive_state != 7 && p->additive_state != 8 && p->additive_state != 9) {
		vec3_t step;
		vec3_t dir;
		vec3_t dest;
		step = p->mass.c_rotation;
		ypr_2_cartes(&step, step);
		step *= p->get_player_cvar(0);
		step *= V_MIN(0.1f, dt);
		p->request_additive_anim(1);
		float dist = (p->walk_goal - pos).length();
		if (!(dist <= 5.0f) && (dest = pos + step, !((pos - dest).length_squared() >= (pos - p->walk_goal).length_squared()))) {
			p->request_main_anim(3);
			p->move_along_ground(step);
		} else {
			p->request_main_anim(1);
			if (dist + step.length() > 5.0f) {
				step.normalize();
				step *= dist;
				p->move_along_ground(step);
			}
			dir = p->use_target->get_world_pos() - p->get_world_pos();
			dir[1] = 0.0f;
			vec3_normalize(&dir);
			p->mass.axial.inverse.mult_vector(&dir, dir);
			if (dir[0] <= 0.0f) {
				if (uses_lever_anim(p))
					p->request_additive_anim(8);
				else
					p->request_additive_anim(6);
			} else {
				if (uses_lever_anim(p))
					p->request_additive_anim(9);
				else
					p->request_additive_anim(7);
			}
		}
	} else {
		if ((p->use_target->type & 0x20) && (p->use_target->type_user & 0x20)) {
			button = (area_switch_e *)p->use_target;
			button->set_button_pressed(0);
			button->set_button_held(0);
		} else if ((p->use_target->type & 2) && (p->use_target->type_user & 0x10000)) {
			item = (activated_item_e *)p->use_target;
		}
		if (activated_target) {
			if (button && button->switch_type == 0) {
				if (p->input_bits & PI_UP) {
					skmod_set_anim_parm(p->model_inst, p->additive_anims[0], 2, 0.0);
					button->set_button_pressed(1);
					button->set_button_held(1);
				} else {
					skmod_set_anim_parm(p->model_inst, p->additive_anims[0], 2, 1.0);
				}
			}
			if (get_anim_time_left(p->model_inst, p->additive_anims) <= 0.0f) {
				p->use_target = 0;
				p->set_state(3);
			}
		} else {
			float delay = uses_lever_anim(p) ? 0.45f : 0.55f;
			float start = skmod_get_anim_parm(p->model_inst, p->additive_anims[0], 0);
			if (!activated_target && skmod_get_time() - start >= delay) {
				if (button) {
					button->set_button_pressed(1);
					button->set_button_held(0);
				} else {
					item->activate_item(p);
				}
				activated_target = true;
			}
		}
	}
}

// The linker folded this copy with player_state_0_t::physics (0x7fa10).
void player_state_11_t::physics(actor_player_e *p)
{
	p->apply_gravity();
}

void player_state_11_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (!activated_target && p->additive_state != 6 && p->additive_state != 7 && p->additive_state != 8 && p->additive_state != 9) {
		if (desc->is_forward_contact && (desc->entity->type & 2) && (desc->entity->type_user & 0x20) && p->mass.stop_matcher.validate(desc->entity))
			((actor_base_e *)desc->entity)->take_damage(0, 100000.0f, p->get_world_velocity(), p, p);
	}
}

// The linker folded this copy with player_state_0_t::update_controls (0x87b50).
void player_state_11_t::update_controls(actor_player_e *p)
{
	if (p->held_weapon)
		p->held_weapon->command &= ~WPF_FIRE;
}

bool player_state_11_t::uses_lever_anim(actor_player_e *p)
{
	bool result = false;
	if (p && p->use_target && (p->use_target->type & 0x20) && (p->use_target->type_user & 0x20))
		result = ((area_switch_e *)p->use_target)->animation_type == 1;
	return result;
}
