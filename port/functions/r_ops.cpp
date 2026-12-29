// unit: src/p3shared/r_ops.cpp
// replaces: bool light_points(ireg_t *r, unsigned long *dst, const vec3_t *points, const vec3_t *normals, int count, light_qual_t quality)
// Port: in two parts. Which lamps reach a packet is a question to the engine, what they give is not: platform/render_batch.h asks first and has the rest done later.

// The lamps for one instruction, as many as it takes, in their order
int port_find_lamps(const r_proto_t *proto, const rpacket_t *packet, const matrix_t *modelview, bool moving_only, light_e **found, int most)
{
	int limit = proto->ls_limit, count = 0, i, n;
	if (!limit)
		limit = 4;
	float radius;
	const vec3_t *center = packet->driver->bound(packet, proto, &radius);
	vec3_t position;
	if (proto->flags & 1)
		position = *center;
	else
		mult_point_matrixf(&position, center, modelview, 1, sizeof(vec3_t), sizeof(vec3_t));
	light_e **lights;
	if (proto->flags & 0x20) {
		const vptrlist_t *list = packet->driver->custom_lights(packet, proto);
		for (const vptrlist_t::node_t *node = list->get_first(); node && count < most; node = list->get_next(node)) {
			found[count] = (light_e *)vptrlist_t::get_ptr(node);
			found[count++]->get_world_pos();
		}
	} else if (!moving_only) {
		n = rend_get_light_set(position, radius, &lights, limit, false);
		for (i = 0; i < n && count < most; i++)
			found[count++] = lights[i];
	}
	n = rend_get_light_set(position, radius, &lights, limit, true);
	for (i = 0; i < n && count < most; i++)
		found[count++] = lights[i];
	return count;
}

// Adds up the lights that reach the packet; false: there is none and the colours are not set.
bool light_points(ireg_t *r, unsigned long *dst, const vec3_t *points, const vec3_t *normals, int count, light_qual_t quality)
{
	enum { MOST = 64 };
	light_e *found[MOST], **lamps = found;
	const matrix_t *m = r->proto->flags & 1 ? port_camera() : r->i_modelview;
	float radius;
	const vec3_t *center = r->vpacket->driver->bound(r->vpacket, r->proto, &radius);
	int n = 0;
	if (!port_drawing.camera)
		n = port_find_lamps(r->proto, r->vpacket, r->modelview, r->dyn_only != 0, found, MOST);
	else
		for (const port_lamps_t *l = port_drawing.lamps; l; l = l->next)
			if (l->inst == r->inst) {
				n = l->count;
				lamps = l->lamp;
				break;
			}
	for (int i = 0; i < n; i++)
		lamps[i]->luminate(dst, i ? dst : NULL, points, normals, count, *m, *center, quality);
	return n != 0;
}
