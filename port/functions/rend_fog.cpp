// unit: src/prism3d/rend_fog.cpp
// replaces: P3_EXPORT int rend_get_light_set(const vec3_t &pos, float radius, light_e ***set, int count, uchar_or_bool is_static)
// Port: the same choice. It is made for each lit packet and each mesh with a light map among all lamps, and mostly none is near. Nothing moves while the engine
// draws, so the places of the lamps are asked for once in a pass (port_pass), and four are looked at together.
#include "vectors.h"
static int port_pass;  // 0: not drawing
struct light_places_t {
	int pass, count;
	float place[4][MAX_LIGHTS];  // x, y, z and how far it shines
};

void port_pass_begin()
{
	static int passes;
	if (port_batches.flush)
		port_batches.flush(true);
	port_pass = ++passes;
	if (port_trace_on)
		port_trace_begin("record", PT_WORK, 0);
}
void port_pass_end()
{
	port_pass = 0;
	if (port_batches.flush)
		port_batches.flush(false);
	if (port_trace_on)
		port_trace_end();
}

P3_EXPORT int rend_get_light_set(const vec3_t &pos, float radius, light_e ***set, int count, uchar_or_bool is_static)
{
	static light_places_t all[2];
	light_places_t *places = &all[is_static != 0];
	float (*place)[MAX_LIGHTS] = places->place, chosen[4][MAX_LIGHTS];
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
	if (!port_pass || places->pass != port_pass || places->count != n) {
		places->pass = port_pass;
		places->count = n;
		for (i = 0; i < n; i++) {
			vec3_t at = list[i]->get_world_pos();
			for (j = 0; j < 3; j++)
				place[j][i] = at[j];
			place[3][i] = list[i]->mass.bound_radius;
		}
		for (; i & 3; i++)
			place[3][i] = place[0][i] = place[1][i] = place[2][i] = 0.0f;
	}
	// Only the lamps that are near, in the order of the list: where they stand in it, and how bright they are
	static int spot[MAX_LIGHTS];
	int found = 0;
	for (i = 0; i < n; i += 4) {
		float4 at[4];
		for (j = 0; j < 4; j++)
			memcpy(&at[j], &place[j][i], sizeof(float4));
		float4 x = at[0] - pos[0], y = at[1] - pos[1], z = at[2] - pos[2], r = at[3] + radius, dist = x * x + y * y + z * z;
		int4 near = dist < r * r;
		if (near[0] | near[1] | near[2] | near[3])
			for (j = 0; j < 4 && i + j < n; j++)
				if (near[j]) {
					lum[found] = list[i + j]->mass.get_luminance_sq(dist[j]);
					spot[found] = i + j;
					found += lum[found] != 0.0f;
				}
	}
	for (; light_set_count < count && found; light_set_count++) {
		int best = 0;
		for (j = 1; j < found; j++)
			if (lum[j] > lum[best])
				best = j;
		int k = spot[best];
		light_set[light_set_count] = list[k];
		list[k] = list[--n];  // the last one of the list takes its place
		for (j = 0; j < 4; j++) {
			chosen[j][light_set_count] = place[j][k];
			place[j][k] = place[j][n];
		}
		found--;
		if (spot[found] == n)
			lum[best] = lum[found];
		else
			for (j = best; j < found; j++) {
				lum[j] = lum[j + 1];
				spot[j] = spot[j + 1];
			}
	}
	if (light_set_count) {  // the chosen ones go behind the others
		memcpy(&list[n], light_set, light_set_count * sizeof(light_e *));
		for (j = 0; j < 4; j++)
			memcpy(&place[j][n], chosen[j], light_set_count * sizeof(float));
		*set = light_set;
	} else
		*set = 0;
	return light_set_count;
}
