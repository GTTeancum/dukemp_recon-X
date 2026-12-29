// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_EXPLODER_E_H
#define GAME_ACTOR_EXPLODER_E_H
#include "game/gen/actor_game_fielder_e.h"

class spawner_entity_e;

class actor_exploder_e : public actor_game_fielder_e {	// size 0xc84
public:
	int *contents;	// 0xb7c
	int contents_count;	// 0xb80
	int scheme_type;	// 0xb84
	bool ambient;	// 0xb88
	pin_t destroyed;	// 0xb8c
	int contents_family;	// 0xbf4, kind of container
	int container_type;	// 0xbf8
	float break_health;	// 0xbfc
	snd_element_t *break_sound;	// 0xc00
	dstring_t debris_type;	// 0xc04
	def_obj_t *exploder_def;	// 0xc08
	const char *break_sound_path;	// 0xc0c
	int explosion_sound_kind;	// 0xc10
	int contents_spawner_uid;	// 0xc14
	spawner_entity_e *contents_spawner;	// 0xc18
	pin_t explode;	// 0xc1c
	actor_exploder_e();
	virtual ~actor_exploder_e();
	virtual evalue_def_t *get_evalue_root();
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &) { return 0; }
	virtual void c_handler();
	virtual void init();
	virtual void post_init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *get_damage_effect_script(float *);
	virtual void handle_net_message(unsigned char message);
	virtual void load_default_exploder(const char *type_name) { load_exploder(type_name, 0); }	// slot 143
	virtual void break_open();	// slot 144
	virtual void play_break_effects(int how);	// slot 145
	void load_exploder(const char *type_name, int variant);	// 0x683d0
	void init_contents_spawner();	// 0x68230: makes the spawner of the contents
	const char *get_content_script(int index);	// 0x684b0, name ours
	void load_exploder_bounds();	// 0x68a50
	static evalue_def_t evd_contents, evd_rotation, evd_scheme_type, evd_ambient;
	static evalue_def_t *last_evalue_def() { return &evd_ambient; }
};

#endif
