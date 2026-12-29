#ifndef GAME_SKMOD_INSTANCE_H
#define GAME_SKMOD_INSTANCE_H
#include "p3/p3_math.h"
#include "p3/if_ci.h"
#include "plugins/granny.h"

// Memory of a model instance of skmod.dll as this module reads it; names ours.
class model_inst_t {
public:
	int current;	// members: skmod_inst_t in src/skmod/skmod.cpp
	void *model;
	granny_sequence_t sequence;
	granny_state_t state;
	granny_rendering_t rendering;
	bool unk_e4;
	int control;
	vec3_t center;
	float radius;
	void *item;
	int part_count;	// 0x100
	int unk_104[4];
	int *vertex_counts;	// 0x114
	int *index_counts;	// 0x118
	void *unk_11c[2];
	vec2_t **texcoords;	// 0x124
	void *unk_128[2];
	c_item_t **shaders;	// 0x130
};

#endif
