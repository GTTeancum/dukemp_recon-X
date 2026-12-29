// unit: src/p3shared/r_device.cpp
// replaces: void r_device_t::update()
// Port: a light map with a lamp that flickers is mixed again in each frame. The original copies all of it first, 247 KB in demo002, for 10 x 38 pixels that change. What has
// not changed is not read after that (changed_part in platform/render.cpp), unless the texture has to be made, so here only the part is copied that this frame or the
// last one changes. Where lamps move, all of it is still copied: what they change is not known before.

static inline bool port_meets(const hbmp_t *patch, const srect_t &part)
{
	return patch->x_offset < part.r && patch->x_offset + patch->x_size > part.l && patch->y_offset < part.b && patch->y_offset + patch->y_size > part.t;
}

// free_light_e and spot_light_e light what they reach, whatever the patch; the others change nothing outside of it
static bool stays_in_patch(light_e *lamp)
{
	const char *name = lamp->get_classname();
	return strcmp(name, "free_light") && strcmp(name, "flashlight") && strcmp(name, "spot_light");
}

// false: all of it is needed
static bool port_part_of(const c_item_t *item, const hbmp_t *bitmap, srect_t *part)
{
	if (port_plain || !item->hw_data || bitmap->x_orig != bitmap->x_size || bitmap->y_orig != bitmap->y_size)
		return false;
	hbmp_t sum = *bitmap;  // with the change of the last time
	for (const hbmp_t *patch = bitmap->next; patch; patch = patch->next)
		if (patch->l.ctrl) {
			if (!stays_in_patch(patch->l.ctrl))
				return false;
			sum.set_change(patch->x_offset, patch->y_offset, patch->x_offset + patch->x_size, patch->y_offset + patch->y_size);
		}
	*part = sum.change;
	return part->l < part->r && part->t < part->b && part->r <= bitmap->x_size && part->b <= bitmap->y_size;
}

// port_compare: mixes all of it and compares what the renderer will read
static bool same_as_whole(r_proto_t *proto, const hbmp_t *bitmap, const hbmp_t *made, const matrix_t &matrix)
{
	hbmp_t all = *made;
	size_t size = bitmap->x_size * bitmap->y_size * 4;
	bool same = true;
	all.surface = malloc(size);
	memcpy(all.surface, bitmap->surface, size);
	for (hbmp_t *patch = bitmap->next; patch; patch = patch->next)
		if (patch->l.ctrl)
			patch->l.ctrl->update(proto, &all, patch, matrix);
		else
			map_add_patch((unsigned char *)all.surface, (unsigned char *)patch->surface, all.x_size, all.y_size, patch->x_size, patch->y_size, patch->x_offset, patch->y_offset);
	for (unsigned int y = made->change.t; y < (unsigned int)made->change.b; y++) {
		unsigned int at = y * all.x_size + made->change.l;
		same &= !memcmp((const unsigned long *)all.surface + at, (const unsigned long *)made->surface + at, (made->change.r - made->change.l) * 4);
	}
	free(all.surface);
	return same;
}

void r_device_t::update()
{
	if (!reg.shader->pass_count || !reg.proto->lmap_item || !(reg.vpacket->flags & 1))
		return;
	float radius;
	const vec3_t *center = reg.vpacket->driver->bound(reg.vpacket, reg.proto, &radius);
	vec3_t position;
	mult_point_matrixf(&position, center, reg.modelview, 1, sizeof(vec3_t), sizeof(vec3_t));
	light_e **lights;
	int count = rend_get_light_set(*center, radius, &lights, 4, true);
	hbmp_t *bitmap = (hbmp_t *)reg.proto->lmap_item->get_mem_fix();
	hbmp_t *patch;
	int i;
	if (count || (int)reg.proto->lmap_item->user_p > 1 || (bitmap->flags & 0x2000)) {
		bool lit = false;
		if (bitmap->flags & 0x2000) {
			lit = true;
			bitmap->flags &= ~0x2000;
		}
		if (!count) {
			for (patch = bitmap->next; patch; patch = patch->next) {
				if (patch->l.ctrl && patch->l.ctrl->change > patch->l.stamp)
					{
						lit = true;
						break;
					}
			}
		} else {
			lit = true;
			bitmap->flags |= 0x2000;
		}
		if (!lit)
			goto done;
		reg.proto->lmap_item->im_data = &light_map.bitmap;
		light_map.bitmap = *bitmap;
		light_map.bitmap.flags |= 0x1000;
		light_map.bitmap.next = NULL;
		light_map.bitmap.l.ctrl = NULL;
		light_map.bitmap.surface = light_map.surface;
		srect_t part;
		bool whole = count || !port_part_of(reg.proto->lmap_item, bitmap, &part);
		if (whole)
			mm_memcpy(light_map.surface, bitmap->surface, bitmap->x_orig * bitmap->y_orig * 4);
		else
			for (unsigned int y = part.t; y < (unsigned int)part.b; y++) {
				unsigned int at = y * bitmap->x_size + part.l;
				memcpy((unsigned long *)light_map.surface + at, (const unsigned long *)bitmap->surface + at, (part.r - part.l) * 4);
			}
		light_map.bitmap.reset_change();
		for (i = 0; i < count; i++)
			lights[i]->update(reg.proto, &light_map.bitmap, NULL, *reg.i_modelview);
		for (patch = bitmap->next; patch; patch = patch->next) {
			light_e *light = patch->l.ctrl;
			if (light) {
				light->update(reg.proto, &light_map.bitmap, patch, *reg.i_modelview);
				patch->l.stamp = light->change;
			} else if (whole || port_meets(patch, part))
				map_add_patch((unsigned char *)light_map.bitmap.surface, (unsigned char *)patch->surface, light_map.bitmap.x_size, light_map.bitmap.y_size,
					patch->x_size, patch->y_size, patch->x_offset, patch->y_offset);
		}
		srect_t change = bitmap->change;
		bitmap->change = light_map.bitmap.change;
		light_map.bitmap.set_change(change.l, change.t, change.r, change.b);
		if (!whole && port_compare)
			port_compared("part of a light map", same_as_whole(reg.proto, bitmap, &light_map.bitmap, *reg.i_modelview));
		reg.proto->lmap_item->flags &= ~CI_HW;
	}
done:
	reg.proto->lmap_item->unfix(1);
}
