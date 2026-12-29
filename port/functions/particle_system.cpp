// unit: src/duke_base/particle_system.cpp
// replaces: void particle_system_t::debris_stop(psys_debris_t *d)
// Port: what lies on the ground still falls, a little in each frame, and asks what is in its way: in demo002, 400 pieces a frame, each through all objects of the level.
// All that counts here is whether there is anything, so the level is asked first. It nearly always is what they lie on, and then no other object can change the answer.

#include "game/game.h"

static bool port_meets_level(entity_proc_t *server, const vec3_t &from, const vec3_t &to, tmatcher_t *stop, tmatcher_t *coll)
{
	object_e *level = (object_e *)server->world;
	if (port_plain || !level || !level->mass.physics || !(to - from).length_squared() || !stop->validate(level) && !coll->validate(level))
		return false;
	const vec3_t &pos = level->get_world_pos();
	vec3_t rfrom, rto, hit;
	float length = vec3_dist(from, to);
	rfrom.subm(from, pos);
	rto.subm(to, pos);
	const bsphere_t &sphere = level->mass.bsphere;  // the original passes over an object that is not near (bsphere_t::overlap_edge)
	float reach = (length + sphere.radius) * (length + sphere.radius);
	return !(get_edge_squaredist(rfrom, rto, sphere.center) > sphere.radsqr || vec3_dist_squared(sphere.center, rfrom) > reach || vec3_dist_squared(sphere.center, rto) > reach)
		&& level->ray_collide(from, to, &hit, 0, 0, 0);
}

void particle_system_t::debris_stop(psys_debris_t *d)
{
	if (!d)
		return;
	vec3_t start = d->position;
	vec3_t end = start + d->velocity * frame_time;
	vec3_t hit;
	if (port_meets_level(server, start, end, &stop_matcher, &coll_matcher)) {
		if (port_compare) {
			bool found = phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher);
			const vdatalist_t::node_t *node = phys_collide_history(server)->get_first();
			const colldesc_t *desc = found && node ? (const colldesc_t *)vdatalist_t::get_data(node) : 0;
			port_compared("debris that lies", desc && desc->entity && ((object_e *)desc->entity)->mass.physics);
		}
	} else {
		if (!phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher))
			return;
		const vdatalist_t::node_t *node = phys_collide_history(server)->get_first();
		if (!node)
			return;
		const colldesc_t *desc = (const colldesc_t *)vdatalist_t::get_data(node);
		if (!desc || !desc->entity || !((object_e *)desc->entity)->mass.physics)
			return;
	}
	d->velocity.set(0.0f, 0.0f, 0.0f);
	d->spin.set(0.0f, 0.0f, 0.0f);
	d->stopped = true;
}
