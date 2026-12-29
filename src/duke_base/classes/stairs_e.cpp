// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/stairs_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include "pmd/engine_inline.h"

const char *classname_stairs = "stairs";

static const bool def_outside_lit = true;

evalue_def_t stairs_e::evd_outside_lit = { map_object_e::last_evalue_def(), "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(stairs_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

stairs_e::stairs_e()
{
	type |= 0x200000;
	type_user |= 0x40;
	mass.physics = 1;
	outside_lit = true;
}

stairs_e::~stairs_e()
{
}

void stairs_e::init()
{
	object_e::init();
	calc_mesh_bounds();
}

// The corners are read as plain floats: with operator[] of vec3_t the inline budget of the function runs out before c_item_t::fix.
#define COORD(v, n) (((const float *)&(v))[n])
#define EXTEND_LO(d, v) do { (d) = V_MIN(d, v); } while (0)
#define EXTEND_HI(d, v) do { (d) = V_MAX(d, v); } while (0)

// Bounding box of all vertices
void stairs_e::calc_mesh_bounds()
{
	vec3_t lo(0.0f, 0.0f, 0.0f);
	vec3_t hi(0.0f, 0.0f, 0.0f);
	c_item_t *item = mesh_item;
	if (item) {
		mesh_table_t *data = (mesh_table_t *)item->get_mem_fix();
		if (!data)
			return;
		unsigned int count = data->count;
		for (unsigned int i = 0; i < count; i++) {
			mesh_t *mesh = data->meshes[i];
			if (mesh) {
				for (int j = 0; j < (int)mesh->vertex_count; j++) {
					EXTEND_LO(lo[0], COORD(mesh->vertices[j], 0));
					EXTEND_LO(lo[1], COORD(mesh->vertices[j], 1));
					EXTEND_LO(lo[2], COORD(mesh->vertices[j], 2));
					EXTEND_HI(hi[0], COORD(mesh->vertices[j], 0));
					EXTEND_HI(hi[1], COORD(mesh->vertices[j], 1));
					EXTEND_HI(hi[2], COORD(mesh->vertices[j], 2));
				}
			}
		}
		mesh_item->unfix(1);
	}
	mass.bbox.set(lo, hi);
	mass.bbox.expand();
}
