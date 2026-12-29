// actor_teleffect: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_TELEFFECT_E_H
#define GAME_ACTOR_TELEFFECT_E_H
#include "game/gen/actor_base_e.h"

extern const char *classname_actor_teleffect;
extern const char *classname_flashlight;

#include "game/game_types.h"

class flashlight_e;

struct teleffect_ring_t {	// size 0x1c: strip of triangles around the model
	vec3_t *vertices;	// 0x0
	int vertex_count;	// 0x4
	vec2_t *coords;	// 0x8
	unsigned short *indices;	// 0xc
	unsigned long *colors;	// 0x10
	int index_count;	// 0x14
	vec3_t *normals;	// 0x18
};

class actor_teleffect_e : public actor_base_e {	// size 0xdd8
public:
	c_item_t *model;	// 0xa64
	c_item_t *sprite_shader;	// 0xa68
	c_item_t *model_shader;	// 0xa6c
	c_item_t *ring_shader;	// 0xa70
	teleffect_ring_t ring;	// 0xa74
	bool field_a90;	// 0xa90
	bool reverse;	// 0xa91
	double start_time;	// 0xa98
	vec3_t *part_mesh[64];	// 0xaa0: copy of the mesh of every part: vertices, normals, indices
	unsigned long part_color[64];	// 0xba0
	unsigned int part_mesh_size[64];	// 0xca0
	vec3_t maxs;	// 0xda0
	vec3_t mins;	// 0xdac
	int part_count;	// 0xdb8
	sprite_t *rising;	// 0xdbc
	sprite_t *falling;	// 0xdc0
	int rising_count;	// 0xdc4
	int falling_count;	// 0xdc8
	snd_element_t *sound_out;	// 0xdcc
	snd_element_t *sound_in;	// 0xdd0
	flashlight_e *light;	// 0xdd4
	actor_teleffect_e();
	virtual ~actor_teleffect_e();
	virtual const char *get_classname() { return classname_actor_teleffect; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	void start_effect(c_item_t *new_model, bool backwards);	// 0x748a0
	bool is_effect_finished();	// 0x749b0
	void update_ring();	// 0x74bb0
	void draw_ring();	// 0x74d90
	void draw_model_overlay();	// 0x74df0
	void draw_sprites();	// 0x74f50
	void init_ring();	// 0x74ff0
	void alloc_part_meshes();	// 0x75240
	void copy_part_meshes(bool measure);	// 0x75370
	void init_sprites();	// 0x75660
	void deform_model_overlay();	// 0x75b50
	void fade_model();	// 0x75e00
	void update_sprites();	// 0x75f80
	void set_effect_model(c_item_t *new_model);	// 0x76130
};

#endif
