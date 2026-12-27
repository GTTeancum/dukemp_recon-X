// unit: src/prism3d/rend_fog.cpp
// replaces: P3_EXPORT int rend_get_light_set(const vec3_t &pos, float radius, light_e ***set, int count, uchar_or_bool is_static)
// Port: the same choice. It is made for each lit packet among all lights, and nothing moves while the engine draws: the places of the lights are asked for once in a pass.
struct light_place_t {
	light_e *light;
	int pass;
	vec3_t pos;
	float bound;
};

static int pass, passes;  // pass: 0 outside of one

void port_pass_begin() { pass = ++passes; }
void port_pass_end() { pass = 0; }

P3_EXPORT int rend_get_light_set(const vec3_t &pos, float radius, light_e ***set, int count, uchar_or_bool is_static)
{
	static light_place_t places[2][MAX_LIGHTS];
	light_place_t *place = places[is_static != 0];
	light_e **list;
	int i, j, n;

	if (is_static) {
		n = static_lights_count;
		list = static_light_table;
	} else {
		n = num_dynamic_lights;
		list = lights;
	}
	if (!n)
		return 0;
	light_set_count = 0;
	bool any = false;
	for (i = 0; i < n; i++) {
		light_place_t *p = &place[i];
		if (!pass || p->pass != pass || p->light != list[i]) {
			p->light = list[i];
			p->pass = pass;
			p->pos = list[i]->get_world_pos();
			p->bound = list[i]->mass.bound_radius;
		}
		float dist = vec3_dist_squared(p->pos, pos);
		float r = p->bound + radius;
		if ((double)dist < r * r) {
			lum[i] = list[i]->mass.get_luminance_sq(dist);
			any |= lum[i] != 0.0f;
		} else
			lum[i] = 0.0f;
	}
	for (i = 0; any && i < count; i++) {
		for (j = 0; j < n; j++)
			if (lum[j] != 0.0f)
				break;
		if (j >= n)
			break;
		float best = lum[j];
		light_e *light = list[j];
		int k = j;
		for (j++; j < n; j++) {
			if (lum[j] > best) {
				k = j;
				best = lum[j];
				light = list[j];
			}
		}
		n--;
		list[k] = list[n];
		lum[k] = lum[n];
		place[k] = place[n];
		light_set[light_set_count++] = light;
	}
	if (light_set_count) {
		memcpy(&list[n], light_set, light_set_count * sizeof(light_e *));
		*set = light_set;
	} else
		*set = 0;
	return light_set_count;
}
