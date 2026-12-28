// unit: src/duke_base/classes/map_e.cpp
// replaces: void map_e::client_destroy()
// Port: which meshes of a level can be seen. The original walks a tree of spheres for each sector: some 1,250 nodes and 500 meshes, all over the memory, to find
// 90 to 130 meshes. Here the spheres of a sector's meshes lie one behind the other (sector_view_t, made once for a level), and four are compared at a time.
// The meshes that are drawn and their order are the same.
#include "vectors.h"

typedef float floats_t __attribute__((vector_size(16), aligned(4)));
struct spheres_t {  // of four meshes
	floats_t x, y, z, radius;  // no mesh: the radius is so negative that nothing sees it
	unsigned short index[4];
};

struct sector_view_t {
	vec3_t center;  // of all of it
	float radius;
	int first, count;  // in level_view_t::spheres
};

struct level_view_t {
	level_view_t *next;
	map_e *map;
	spheres_t *spheres;
	sector_view_t sectors[1];
};
static level_view_t *level_views;

// The meshes of a tree in the order in which draw_sector would come to them, each once.
static int list_meshes(const sector_node_t *node, unsigned short *list, int count, unsigned char *listed)
{
	if (node->back || node->front) {
		count = list_meshes(node->back, list, count, listed);
		return list_meshes(node->front, list, count, listed);
	}
	for (int i = 0; i < node->list.count; i++) {
		unsigned short index = node->list.indexes[i];
		if (!listed[index])
			list[count++] = index;
		listed[index] = 1;
	}
	return count;
}

static level_view_t *make_level_view(map_e *map, const visible_tree_t *tree, const mesh_table_t *table)
{
	level_view_t *view = (level_view_t *)calloc(1, sizeof(level_view_t) + tree->count * sizeof(sector_view_t));
	unsigned short *list = (unsigned short *)malloc((table->count + 1) * sizeof(unsigned short));
	unsigned char *listed = (unsigned char *)malloc(table->count + 1);
	int used = 0, room = 0;

	for (unsigned int s = 0; s < tree->count; s++) {
		const sector_node_t *top = tree->sectors[s]->tree;
		sector_view_t *sector = &view->sectors[s];
		memset(listed, 0, table->count + 1);
		int count = list_meshes(top, list, 0, listed);
		sector->center = top->center;
		sector->radius = top->radius;
		sector->first = used;
		sector->count = (count + 3) / 4;
		used += sector->count;
		if (used > room) {
			room = used * 2;
			view->spheres = (spheres_t *)realloc(view->spheres, room * sizeof(spheres_t));
		}
		for (int i = 0; i < sector->count * 4; i++) {
			spheres_t *four = &view->spheres[sector->first + i / 4];
			const mesh_t *mesh = table->meshes[list[i < count ? i : 0]];
			four->x[i % 4] = mesh->center[0];
			four->y[i % 4] = mesh->center[1];
			four->z[i % 4] = mesh->center[2];
			four->radius[i % 4] = i < count ? mesh->radius : -1e30f;
			four->index[i % 4] = list[i < count ? i : 0];
		}
	}
	free(listed);
	free(list);
	view->map = map;
	view->next = level_views;
	level_views = view;
	return view;
}

static void drop_level_view(map_e *map)
{
	for (level_view_t **p = &level_views; *p; p = &(*p)->next)
		if ((*p)->map == map) {
			level_view_t *view = *p;
			*p = view->next;
			free(view->spheres);
			free(view);
			return;
		}
}

// Which of the spheres can be seen: rend_sphere_visible for four at a time. hidden: not 0 for those that cannot.
static void hide_spheres(const spheres_t *four, int count, int4 *hidden)
{
	const float (*p)[4] = port_frustum;

	for (; count; count--, four++, hidden++) {
		const float4 x = four->x, y = four->y, z = four->z, radius = four->radius;
		int4 out = x * p[0][0] + y * p[0][1] + z * p[0][2] - p[0][3] + radius <= 0.0f;
		for (int i = 1; i < 6; i++)
			out |= x * p[i][0] + y * p[i][1] + z * p[i][2] - p[i][3] + radius <= 0.0f;
		*hidden = out;
	}
}

void map_e::client_destroy()
{
	drop_level_view(this);
	if (lightmap_item) {
		ci_unlock(lightmap_item);
		ci_dec_refs(lightmap_item);
	}
	mesh_table_t *table = (mesh_table_t *)ci_get_mem_nofail(mesh_item);
	for (unsigned int i = 0; i < table->count; i++)
		packets[i]->dec_refs();
	mem_sys_free(packets);
	packets = 0;
	ci_dec_refs(mesh_item);
}

// unit: src/duke_base/classes/map_e.cpp
// replaces: void map_e::draw_geometry(const vec3_t &pos)
void map_e::draw_geometry(const vec3_t &pos)
{
	enum { PART = 64 };
	int4 hidden[PART];

	stamp++;
	if (!mesh_item) {
		error("no geometry present!");
		return;
	}
	mesh_table_t *table = (mesh_table_t *)ci_get_mem_fix(mesh_item);
	if (lightmap_item)
		ci_fix(lightmap_item);
	visible_tree_t *tree = visible_item ? (visible_tree_t *)ci_get_mem_fix(visible_item) : 0;
	if (!tree) {
		for (unsigned int i = 0; i < table->count; i++) {
			mesh_t *mesh = table->meshes[i];
			if (mesh->always && (mesh->max_dist ? rend_sphere_visible_dist(mesh->center, mesh->radius, mesh->max_dist) : rend_sphere_visible(mesh->center, mesh->radius)))
				draw_mesh(i, mesh, mesh->shader);
		}
	} else {
		level_view_t *view = level_views;
		while (view && view->map != this)
			view = view->next;
		if (!view)
			view = make_level_view(this, tree, table);
		visible_node_t *node = tree->root;
		while (node->back)
			node = point_right(pos, *(const vec4_t *)node->plane) ? node->front : node->back;
		for (int i = 0; i < node->list.count; i++) {
			const sector_view_t *sector = &view->sectors[node->list.indexes[i]];
			if (!rend_sphere_visible(sector->center, sector->radius))  // also works out port_frustum, if the view is a new one
				continue;
			const spheres_t *four = &view->spheres[sector->first];
			for (int left = sector->count, part; left; left -= part, four += part) {
				part = left < PART ? left : PART;
				hide_spheres(four, part, hidden);
				for (int k = 0; k < part * 4; k++) {
					if (((const int *)hidden)[k])
						continue;
					unsigned int index = four[k / 4].index[k % 4];
					mesh_t *mesh = table->meshes[index];
					if (mesh->stamp == stamp)
						continue;
					mesh->stamp = stamp;
					if (!mesh->max_dist || rend_sphere_visible_dist(mesh->center, mesh->radius, mesh->max_dist))
						draw_mesh(index, mesh, mesh->shader);
				}
			}
		}
		ci_unfix(visible_item);
	}
	if (lightmap_item)
		ci_unfix(lightmap_item);
	ci_unfix(mesh_item);
}
