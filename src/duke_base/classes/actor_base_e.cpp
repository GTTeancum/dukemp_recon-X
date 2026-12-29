

// Names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "p3/p3_collide.h"
#include "game/gen/actor_base_e.h"
#include "game/monst_types.h"
#include "game/ui_window3d.h"
#include "game/gen/monst_base_e.h"
#include "game/gen/actor_proj_damage_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/mover_sub_e.h"
#include "game/gen/ui_handler_default_e.h"
#include "plugins/p3_inl.h"

actor_base_e::actor_base_e()
{
	type |= 2;
	mass.coll_matcher.deny_ptr(this);
	mass.stop_matcher.deny_ptr(this);
	is_suspended = false;
	attached_objects = 0;
	attachment_parent = 0;
	projectiles.list.init_mm(2, &projectiles.mm);
	use_rotated_collision = false;
	popups.init_mm(4, &game_module->mm);
	block_countdown = 0;
}

actor_base_e::~actor_base_e()
{
	attached_object_t *next;
	for (attached_object_t *node = attached_objects; node; node = next) {
		next = node->next;
		unlink_attachment(node->object);
	}
	if (attachment_parent)
		attachment_parent->unlink_attachment(this);
	clear_projectile_shooters();
	while (projectiles.list.get_count())
		projectiles.list.remove_first();
	popups.remove_all();
}

void actor_base_e::destroy()
{
	object_e::destroy();
	while (popups.get_first())
		remove_popup((popup_text_t *)popups.get_ptr(popups.get_first()));
}

void actor_base_e::c_handler()
{
	entity_t::c_handler();
	if (block_countdown > 0) {
		block_countdown--;
	}
}

void actor_base_e::set_dimensions(const vec3_t &size)
{
	mass.dimensions = size;
	build_collision_data();
	compute_bbox();
	compute_bsphere();
}

void actor_base_e::move_to_server(entity_proc_t *new_server)
{
	if (new_server != server) {
		srv_remove(server, this);
		srv_insert(new_server, this);
	}
}

void actor_base_e::possessed()
{
	object_e::possessed();
	if (owner && (owner->type & 1)) {
		((object_e *)owner)->mass.coll_matcher.deny_ptr(this);
		((object_e *)owner)->mass.stop_matcher.deny_ptr(this);
	}
}

void actor_base_e::dropped()
{
	object_e::dropped();
	if (owner && (owner->type & 1)) {
		((object_e *)owner)->mass.coll_matcher.reset_ptr(this);
		((object_e *)owner)->mass.stop_matcher.reset_ptr(this);
	}
}

void actor_base_e::suspend_gameplay()
{
	is_suspended = true;
}

void actor_base_e::resume_gameplay()
{
	is_suspended = false;
}

vec3_t actor_base_e::get_world_velocity()
{
	vec3_t velocity = mass.position_velocity;
	if (owner && (owner->type & 2))
		velocity += ((actor_base_e *)owner)->get_world_velocity();
	return velocity;
}

void actor_base_e::find_ground_position(vec3_t *out, vec3_t from)
{
	vec3_t below, hit;
	below = from;
	below[1] = -1e9f;
	if (phys_bound_collide(server, from, below, mass.dimensions, &hit, &mass.stop_matcher, &mass.stop_matcher)) {
		*out = from;
		(*out)[1] = hit[1];
	}
}

void actor_base_e::link_attachment(actor_base_e *object)
{
	if (object && !object->attachment_parent) {
		attached_object_t *node = (attached_object_t *)mem_sys_alloc(sizeof(attached_object_t));
		node->object = object;
		node->prev = 0;
		node->next = 0;
		if (attached_objects)
			attached_objects->prev = node;
		node->next = attached_objects;
		attached_objects = node;
		object->attachment_parent = this;
	}
}

void actor_base_e::unlink_attachment(actor_base_e *object)
{
	if (object && attached_objects) {
		attached_object_t *next;
		for (attached_object_t *node = attached_objects; node; node = next) {
			next = node->next;
			if (node->object == object) {
				object->attachment_parent = 0;
				if (node->next)
					node->next->prev = node->prev;
				if (node->prev)
					node->prev->next = node->next;
				if (node == attached_objects)
					attached_objects = node->next;
				mem_sys_free(node);
			}
		}
	}
}

void actor_base_e::net_recv_update(bool)
{
	unsigned char code;
	while (net_receive_u8(&code) > 0)
		handle_net_message(code);
}

void actor_base_e::take_damage_from_hit(int type, float damage, const damage_source_t *source)
{
	take_damage(type, damage, source->velocity, source->inflictor, source->attacker);
}

bool actor_base_e::clip_vector(object_e *object, cdata_t *data, const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *hit, vec4_t *plane, void **info)
{
	if (use_rotated_collision) {
		axial_t axial;
		axial.rotate(mass.c_rotation);
		vec3_t start, end, dim;
		dim.addm(mass.dimensions, size);
		mult_point_matrixf(&start, &from, &axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		mult_point_matrixf(&end, &to, &axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		if (!cdata_clip_vector(data, start, end, dim, hit, plane))
			return false;
		mult_point_matrixf(hit, hit, &axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		if (plane)
			transform_plane(plane, axial.matrix);
		return true;
	}
	return object_e::clip_vector(object, data, from, to, size, hit, plane, info);
}

bool actor_base_e::clip_point(object_e *object, cdata_t *data, const vec3_t &pos, const vec3_t &size)
{
	if (use_rotated_collision) {
		axial_t axial;
		axial.rotate(mass.c_rotation);
		vec3_t start, dim;
		dim.addm(mass.dimensions, size);
		mult_point_matrixf(&start, &pos, &axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		return cdata_clip_point(data, start, dim);
	}
	return object_e::clip_point(object, data, pos, size);
}

int actor_base_e::refl_planes(object_e *object, cdata_t *data, const vec3_t &pos, const vec3_t &dir, const vec3_t &size, vec4_t *planes, int max)
{
	if (use_rotated_collision) {
		axial_t axial;
		axial.rotate(mass.c_rotation);
		vec3_t start, vector;
		mult_point_matrixf(&start, &pos, &axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		axial.inverse.mult_vector(&vector, dir);
		int count = object_e::refl_planes(object, data, start, vector, size, planes, max);
		if (count) {
			if (count > 0)
				max = count;
			int i = max - 1;
			do {
				transform_plane(&planes[i], axial.matrix);
			} while (i--);
		}
		return count;
	}
	return object_e::refl_planes(object, data, pos, dir, size, planes, max);
}

void actor_base_e::block(object_e *blocker, object_e *blocked)
{
	if (blocker != blocked && block_countdown <= 0) {
		if ((blocker->type & 0x200000) && (blocker->type_user & 8)) {
			mover_adv_e *mover = (mover_adv_e *)blocker;
			if (mover->when_blocked == 0) {
				take_damage(2, 100000.0f, vec3_t(0.0f, 0.0f, 0.0f), mover, mover);
			} else if (mover->when_blocked == 1) {
				mover->reverse_direction();
				mover->jumped = true;
			}
			if (blocker->type_user & 0x10)
				((mover_sub_e *)blocker)->rewind_path_after_block(this);
		}
		block_countdown = 2;
	}
}

void actor_base_e::add_fired_projectile(actor_proj_damage_e *projectile)
{
	if (projectile && has_fired_projectile(projectile) != true)
		projectiles.list.append(projectile);
}

void actor_base_e::remove_fired_projectile(actor_proj_damage_e *projectile)
{
	if (projectile)
		projectiles.list.remove_ptr_try(projectile);
}

bool actor_base_e::has_fired_projectile(actor_proj_damage_e *projectile)
{
	if (projectile) {
		for (projectiles.pos = projectiles.list.get_first(); projectiles.pos; projectiles.pos = projectiles.list.get_next(projectiles.pos)) {
			if (projectile == projectiles.list.get_ptr(projectiles.pos))
				return true;
		}
	}
	return false;
}

void actor_base_e::clear_projectile_shooters()
{
	for (projectiles.pos = projectiles.list.get_first(); projectiles.pos; projectiles.pos = projectiles.list.get_next(projectiles.pos))
		((actor_proj_damage_e *)projectiles.list.get_ptr(projectiles.pos))->set_shooter(0);
}

void actor_base_e::alert_monsters(float distance)
{
	monst_alert_t alert;
	alert.kind = 0;
	alert.position = get_world_pos();
	spawn_search("s=%d?t=%d?g=%d", sid, 2, 0x20);
	for (entity_t *e = spawn_search_get(); e; e = spawn_search_get()) {
		if ((e->type & 2) && (e->type_user & 0x20) && e != this) {
			monst_base_e *monster = (monst_base_e *)e;
			if (alert.position.dist_squared(monster->get_world_pos()) <= distance)
				monster->receive_alert(&alert);
		}
	}
	spawn_search_stop();
}

float actor_base_e::get_blast_distance(vec3_t pos, object_e *object, float radius)
{
	float size = object->mass.bsphere.radius;
	vec3_t delta;
	if (object->type & 2)
		delta.subm(pos, ((actor_base_e *)object)->get_hit_sphere(&size));
	else
		delta.subm(pos, object->get_world_pos());
	float length2 = delta.length_squared();
	float length = sqrtf(length2);
	if (length - size > radius)
		return radius + 1.0f;
	float min_x = object->mass.bbox.min[0];
	float min_y = object->mass.bbox.min[1];
	float min_z = object->mass.bbox.min[2];
	float max_x = object->mass.bbox.max[0];
	float max_y = object->mass.bbox.max[1];
	float max_z = object->mass.bbox.max[2];
	bool in_x = false, in_y = false, in_z = false;
	if (delta[0] >= min_x && delta[0] <= max_x)
		in_x = true;
	if (delta[1] >= min_y && delta[1] <= max_y)
		in_y = true;
	if (delta[2] >= min_z && delta[2] <= max_z)
		in_z = true;
	if (in_x && in_y && in_z)
		return 0.0f;
	float x0 = delta[0] - min_x;
	float x1 = delta[0] - max_x;
	float y0 = delta[1] - min_y;
	float y1 = delta[1] - max_y;
	float z0 = delta[2] - min_z;
	float z1 = delta[2] - max_z;
	x0 *= x0;
	x1 *= x1;
	y0 *= y0;
	y1 *= y1;
	z0 *= z0;
	z1 *= z1;
	float best = x0;
	best += y1;
	best += z1;
	vec3_t corner(min_x, max_y, max_z);
	float dist = x1;
	dist += y1;
	dist += z1;
	if (dist < best) {
		best = dist;
		corner.set(max_x, max_y, max_z);
	}
	dist = x1;
	dist += y1;
	dist += z0;
	if (dist < best) {
		best = dist;
		corner.set(max_x, max_y, min_z);
	}
	dist = x0;
	dist += y1;
	dist += z0;
	if (dist < best) {
		best = dist;
		corner.set(min_x, max_y, min_z);
	}
	dist = x0;
	dist += y0;
	dist += z1;
	if (dist < best) {
		best = dist;
		corner.set(min_x, min_y, max_z);
	}
	dist = x1;
	dist += y0;
	dist += z1;
	if (dist < best) {
		best = dist;
		corner.set(max_x, min_y, max_z);
	}
	dist = x1;
	dist += y0;
	dist += z0;
	if (dist < best) {
		best = dist;
		corner.set(max_x, min_y, min_z);
	}
	dist = x0;
	dist += y0;
	dist += z0;
	if (dist < best) {
		best = dist;
		corner.set(min_x, min_y, min_z);
	}
	float t = vec3_dot(delta, corner) / length2;
	if (t > 1.0f)
		return 0.0f;
	return (1.0f - t) * length;
}

popup_text_t *actor_base_e::create_popup()
{
	popup_text_t *popup = (popup_text_t *)mem_sys_alloc(sizeof(popup_text_t));
	if (popup) {
		popup->local = false;
		popup->window = 0;
		popup->alpha = 0.0f;
		popup->color = 0;
		popup->pos.set(0.0f, 0.0f, 0.0f);
		popup->width = 0.0f;
		popup->height = 0.0f;
		popup->window = ui_winsert3d_src(server, classname_ui_handler_default, "ui/scripts/scr_actor_text.sc");
		popups.append(popup);
	}
	return popup;
}

void actor_base_e::remove_popup(popup_text_t *entry)
{
	vptrlist_t::node_t *node = popups.find_ptr_try(entry, 0);
	popup_text_t *popup = node ? (popup_text_t *)popups.get_ptr(node) : 0;
	if (node && popup) {
		ui_wremove3d(server, popup->window);
		popups.remove_pos(node);
		mem_sys_free(popup);
	}
}

// The popup texts: each one a quad of its width and height at its position, which may be local to the model.
void actor_base_e::draw(const vec3_t &camera)
{
	object_e::draw(camera);
	for (vptrlist_t::node_t *node = popups.get_first(); node; node = popups.get_next(node)) {
		popup_text_t *popup = (popup_text_t *)popups.get_ptr(node);
		vec3_t axis[2];
		vec3_t pos;
		pos = popup->pos;
		if (popup->local)
			mass.axial.matrix.mult_point(&pos);
		axis[0].set(popup->width, 0.0f, 0.0f);
		axis[1].set(0.0f, popup->height, 0.0f);
		ui_wdraw3d(popup->window, pos, axis[0], axis[1], 1);
	}
}

void actor_base_e::get_camera_shot(camera_shot_t *shot)
{
}

void actor_base_e::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
	mass.axial.rotate(mass.c_rotation);
}

