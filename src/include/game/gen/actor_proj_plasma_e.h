// actor_proj_plasma: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_PROJ_PLASMA_E_H
#define GAME_ACTOR_PROJ_PLASMA_E_H
#include "game/gen/actor_projectile_e.h"
#include "game/electric_finger.h"
#include "game/game_types.h"

class object_e;

// A glow that grows and fades: a square of two triangles that faces the camera. All names are ours.
struct plasma_flash_t {	// size 0x100 (both members of the projectile have 8 more bytes that nothing uses)
	vec3_t shape[6];	// 0x0
	vec3_t pos[6];	// 0x48, the shape in its present size
	vec2_t uv[6];	// 0x90
	unsigned long color[6];	// 0xc0
	c_item_t *shader;	// 0xd8
	vec3_t position;	// 0xdc
	float size;	// 0xe8
	float field_ec;	// 0xec
	float field_f0;	// 0xf0
	float alpha;	// 0xf4
	char unk_f8[8];
};

extern const char *classname_actor_proj_plasma;

// One of the lightning bolts thrown around the ball, with the flash where it ends. All names are ours.
struct plasma_finger_t {	// size 0x4e0
	electric_finger_t finger;	// 0x0
	plasma_flash_t flash;	// 0x394
	char unk_494[12];
	vec3_t hit_point;	// 0x4a0
	vec3_t hit_angles;	// 0x4ac, the way the flash faces
	bool active;	// 0x4b8
	bool flash_on;	// 0x4b9
	vec3_t angles;	// 0x4bc
	char unk_4c8[16];
	double next_spark_time;	// 0x4d8
};

class actor_proj_plasma_e : public actor_projectile_e {	// size 0x27d8
public:
	float scale;	// 0xbd4
	snd_element_t *sound;	// 0xbd8, loop
	bool exploded;	// 0xbdc
	int stage;	// 0xbe0: 0 flying, 1 exploding, 2 the heat fades, 3 done
	c_item_t *particle_shader;	// 0xbe4
	plasma_flash_t core;	// 0xbe8, of the explosion
	vec3_t hit_angles;	// 0xce8
	sprite_t particles[64];	// 0xcf4
	c_item_t *trail_shader;	// 0x17f4
	float trail_time;	// 0x17f8, until the next particle
	plasma_flash_t heat;	// 0x17fc
	bool decal_done;	// 0x18fc
	vec3_t hit_direction;	// 0x1900
	vec3_t hit_position;	// 0x190c
	plasma_finger_t fingers[3];	// 0x1918
	int finger_count;	// 0x27b8
	entity_t *hit_entities[1];	// 0x27bc
	int hit_count;	// 0x27c0
	snd_element_t *hit_sound;	// 0x27c4
	object_e *light;	// 0x27c8, the child called "light"
	bool heat_visible;	// 0x27cc
	int kill_pending;	// 0x27d0
	char unk_27d4[4];
	actor_proj_plasma_e();
	virtual ~actor_proj_plasma_e();
	virtual const char *get_classname() { return classname_actor_proj_plasma; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void set_projectile_property(const char *key, float value);
	virtual void remove();	// slot 136
	void update_finger(plasma_finger_t *f);	// 0x4d0a0
	void update_trail();	// 0x4de20
	void update_explosion_flash();	// 0x4dfe0: grows the flash of the explosion
	void update_impact_heat();	// 0x4e110: grows the heat
	void draw_plasma_ball();	// 0x4e680
	void draw_fingers();	// 0x4e6b0
	void draw_finger_flash(plasma_finger_t *f);	// 0x4e750
	void draw_ball_sprite();	// 0x4e8f0
	void draw_trail();	// 0x4ead0
	void draw_explosion_flash();	// 0x4eb30
	void draw_impact_heat();	// 0x4ebf0
	void place_impact_decal();	// 0x4ecc0
	void set_finger_count(int count);	// 0x4f050
};

#endif
