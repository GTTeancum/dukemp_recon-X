// actor_debris: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_DEBRIS_E_H
#define GAME_ACTOR_DEBRIS_E_H
#include "game/gen/actor_mover_e.h"
#include "game/particle_system.h"
#include "p3/p3_containers.h"

extern const char *classname_actor_debris;

class actor_debris_e : public actor_mover_e {	// size 0xfb4
public:
	pin_t activate;	// 0xb1c
	pin_t output;	// 0xb84
	bool start_active;	// 0xbec
	bool update_enabled;	// 0xbed
	int amount_min;	// 0xbf0
	int amount_max;	// 0xbf4
	float force_multiplier;	// 0xbf8
	float flare_degree;	// 0xbfc
	float time_multiplier;	// 0xc00
	int number_of_uses;	// 0xc04
	bool unlimited_uses;	// 0xc08
	bool auto_reset;	// 0xc09
	bool clear_output;	// 0xc0a
	float scale_min;	// 0xc0c, smallest size of a piece
	float scale_max;	// 0xc10, largest size of a piece
	bool use_gravity;	// 0xc14
	char unk_c15[3];
	int collision_override;	// 0xc18
	bool spawn_offscreen;	// 0xc1c
	char unk_c1d[3];
	float casing_rotation;	// 0xc20
	bool use_casing_sound;	// 0xc24
	bool use_box;	// 0xc25
	char unk_c26[2];
	vec3_t box_size;	// 0xc28, size of the source
	matrix_t box_matrix;	// 0xc34
	vec3_t box_rotation;	// 0xc74
	particle_system_t particles;	// 0xc80
	int type;	// 0xf48
	bool uses_exhausted;	// 0xf4c
	bool keep_after_emission;	// 0xf4d
	char unk_f4e[2];
	float update_time;	// 0xf50, time of this step
	float update_interval;	// 0xf54, length of this step
	float last_update_time;	// 0xf58
	float delay;	// 0xf5c
	float spawn_countdown;	// 0xf60
	float field_f64;	// 0xf64
	float map_gravity_scale;	// 0xf68, factor from the gravity of the map in percent
	float field_f6c;	// 0xf6c
	vec3_t gravity;	// 0xf70
	int size_steps;	// 0xf7c
	char unk_f80[4];
	int spin_steps;	// 0xf84
	float spin_min;	// 0xf88
	float spin_max;	// 0xf8c
	bool was_visible;	// 0xf90
	char unk_f91[3];
	float radius_squared;	// 0xf94
	vec3_t particle_center;	// 0xf98, position of the emitter, set anew every frame
	dstring_t shader_name;	// 0xfa4
	bool use_shader_name;	// 0xfa8
	char unk_fa9[3];
	dstring_t sound_name;	// 0xfac
	snd_element_t *sound;	// 0xfb0
	// the range of one mesh of the source
	void set_mesh_range(psys_mesh_t &mesh, float share)
	{
		mesh.min_size = scale_min;
		mesh.max_size = scale_max;
		mesh.min_count = (int)(amount_min * share);
		mesh.max_count = (int)(amount_max * share);
	}
	// one mesh of the source with its share of the pieces
	void set_mesh(psys_mesh_t &mesh, const char *shader, const char *path, float share)
	{
		mesh.used = true;
		mesh.item = load_particle_mesh(shader, path);
		set_mesh_range(mesh, share);
	}
	// the number of pieces, at least `least`
	int get_amount(int least)
	{
		int amount = least;
		if (amount_max > amount) {
			amount = amount_max;
		}
		return amount;
	}
	void init_glopp();
	void init_pipe_bomb();
	void init_smoke();
	void init_casing();
	void init_brick();
	void init_metal();
	void init_wood();
	void init_sparks();
	void init_generic();
	void init_cinder_block();
	void init_glass();
	void init_earth();
	void init_robot();
	void set_sound(const char *name);
	float random_fraction(int range, float min);	// the code of actor_gibs_e::random_fraction, folded
	float random_size();
	float random_spin();
	void spawn();
	void precache_type(const char *type, bool all);	// 0x65b20; with all set the type is not used
	void spawn_glopp();
	void spawn_pipe_bomb();
	void spawn_smoke();
	void spawn_casing();
	void spawn_sparks();
	void spawn_generic();	// case 8 calls the same address as the pieces: the linker folded two equal bodies
	void spawn_pieces();
	void spawn_robot();
	void random_position(vec3_t *position);
	double get_time() const { return server->loc_time; }	// existence and name inferred, as in monst_base_e
	actor_debris_e();
	virtual ~actor_debris_e();
	virtual const char *get_classname() { return classname_actor_debris; }
	virtual evalue_def_t *get_evalue_root() { return &evd_use_gravity; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return "Selectable_Debris"; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void take_damage_from_hit(int type, float damage, const damage_source_t *source);
	void set_debris_type(const char *type_name);	// 0x655b0
	void set_debris_value(const char *name, float value);	// 0x65780
	void get_position(vec3_t *position);
	void get_radius(float *radius);
	void set_particle_shader(const char *name);	// 0x66250
	void set_casing_sound(const char *name);	// 0x66270
	void set_spin_range(float min, float max);	// 0x662c0
	static evalue_def_t evd_start_active, evd_type, evd_delay, evd_amount_min, evd_amount_max, evd_number_of_uses, evd_auto_reset, evd_rotation, evd_force_multiplier, evd_flare_degree, evd_use_gravity;
	static evalue_def_t *last_evalue_def() { return &evd_use_gravity; }
};

#endif
