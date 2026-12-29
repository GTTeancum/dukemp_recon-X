// Records and helper classes of the game module that are not entities. The class sprite_t is named after the engine symbols;
// all other names and every member name are ours.
#ifndef GAME_GAME_TYPES_H
#define GAME_GAME_TYPES_H
#include "game/game.h"

class sprite_t {	// size 0x2c
public:
	vec3_t pos;	// 0x0
	unsigned long color;	// 0xc
	float size;	// 0x10
	float rotation;	// 0x14
	vec2_t uv0;	// 0x18
	vec2_t uv1;	// 0x20
	sprite_t *next_sprite;	// 0x28
};

// How decal_place puts a decal on a surface
struct decal_params_t {	// size 0x30
	float rotation;	// 0x0, degrees
	float width;	// 0x4
	float height;	// 0x8
	unsigned long color_1;	// 0xc
	unsigned long color_2;	// 0x10
	float max_surface_angle;	// 0x14
	vec3_t up;	// 0x18
	float projection_depth_scale;	// 0x24
	int no_decal_count;	// 0x28
	int *no_decal_materials;	// 0x2c, see game_module_t::get_no_decal_materials
	decal_params_t()
	{
		rotation = 0.0f;
		width = height = 1.0f;
		color_1 = color_2 = 0xffffffff;
		max_surface_angle = 180.0f;
		up.set(0.0f, 1.0f, 0.0f);
		projection_depth_scale = 1.0f;
		no_decal_count = 0;
	}
};

// Entity that something passes through for some time.
struct touch_ignore_t {	// size 0x10
	bool used;	// 0x0
	float time;	// 0x4
	entity_t *entity;	// 0x8
	bool keep_next_update;	// 0xc, the entry survives the next frame
	bool is_permanent;	// 0xd, the entry stays for ever
};

// Description of a pickup: the record that the virtual function 143 of powerup_e returns.
struct pickup_desc_t {	// size 0xe1
	unsigned char check;	// 0x0, of the name
	char name[32];	// 0x1
	char model[64];	// 0x21
	char skin[64];	// 0x61
	char animation[64];	// 0xa1
};

// The strongest input of every interval of 1/320 s, for the last 32 intervals. Filled by 0x8ae80.
struct camera_shot_t;
class actor_player_e;
class input_history_t {	// size 0x120. Names ours: moves the camera ahead of the player ("g_off_*")
public:
	float *side;	// 0x8: pressed direction left (-1) or right (1) of the last intervals
	float *up;	// 0xc: the same for down and up
	float side_average;	// 0x10
	float up_average;	// 0x14
	float old_side_average;	// 0x18
	float old_up_average;	// 0x1c
	double left_time;	// 0x20: last time that the key was down
	double right_time;	// 0x28
	double up_time;	// 0x30
	double down_time;	// 0x38
	float speed;	// 0x40
	int count;	// 0x44
	int side_index;	// 0x48
	double next_time;	// 0x50
	vec3_t offset;	// 0x58
	vec3_t wanted;	// 0x64
	vec3_t old_wanted;	// 0x70
	vec3_t view;	// 0x7c
	float history[32];	// 0x88
	float last_time;	// 0x108
	int index;	// 0x10c
	float peak;	// 0x110
	float move;	// 0x114
	float old_move;	// 0x118
	int frames;	// 0x11c
	input_history_t();	// 0x8a490
	virtual ~input_history_t();	// vtable 0x136e34, slot 0
	void reset_history(bool resize, bool all);	// 0x8a510
	void refresh_offset_cvars();	// 0x8a650
	void update_camera_offset(actor_player_e *p);	// 0x8a700
	void get_camera_offset(actor_player_e *p, double dt, vec3_t *offset_out, camera_shot_t *shot);	// 0x8ab90
	void orient_camera_offset(actor_player_e *p, vec3_t *offset);	// 0x8ac10
	void add(entity_t *owner, float value);
	float average_vertical_offset();	// 0x8af30
};

// Particle of the engine class particle_e, see src/p3shared/particle_e.cpp
class particle_t {	// size 0x38
public:
	sprite_t *sprite;	// 0x0
	vec3_t velocity;	// 0x4
	vec3_t acceleration;	// 0x10
	float life_span;	// 0x1c
	float life;	// 0x20, seconds left
	float spin;	// 0x24, degrees per second
	float alpha;	// 0x28
	float size;	// 0x2c
	particle_t *next;	// 0x30
	particle_t *prev;	// 0x34
};

// What hurts an entity: argument of the virtual function 101 of actor_base_e.
class actor_base_e;
struct damage_source_t {	// size 0x28
	vec3_t velocity;	// 0x0
	vec3_t pos;	// 0xc
	object_e *inflictor;	// 0x18
	actor_base_e *attacker;	// 0x1c
	bool blast;	// 0x20
	float radius;	// 0x24
};

// Square of two triangles that a projectile draws at its position.
struct glow_sprite_t {	// size 0x100
	vec3_t corners[6];	// 0x0
	vec3_t vertices[6];	// 0x48
	vec2_t texcoords[6];	// 0x90
	unsigned long colors[6];	// 0xc0
	c_item_t *shader;	// 0xd8
	vec3_t pos;	// 0xdc
	float size;	// 0xe8
	char unk_ec[8];
	float alpha;	// 0xf4
	char unk_f8[8];
};

struct proj_sprite_t : public glow_sprite_t {	// size 0x108
	float fade_speed;	// 0x100
	float time;	// 0x104
};

#endif
