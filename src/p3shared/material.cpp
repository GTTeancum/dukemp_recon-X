#define P3_API __declspec(dllexport)
#include "p3/p3_entity.h"

material_t::material_t()
{
	surface_friction = 0;
	surface_priority = 0;
}
