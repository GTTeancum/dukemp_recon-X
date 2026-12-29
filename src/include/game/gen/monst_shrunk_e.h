// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_SHRUNK_E_H
#define GAME_MONST_SHRUNK_E_H
#include "game/gen/monst_ground_e.h"

extern const char *classname_actor_gibs;

class monst_shrunk_e : public monst_ground_e {	// size 0xef0
public:
	float sound_time;	// 0xee0, of the next sound
	snd_element_t *sound;	// 0xee4
	const char *sound_name;	// 0xee8
	int morph_target_level;	// 0xeec
	monst_shrunk_e();
	virtual ~monst_shrunk_e();
	virtual void init();
	virtual void destroy();
	virtual void touch(colldesc_t *desc) { actor_game_fielder_e::touch(desc); }
	virtual evalue_def_t *get_evalue_root() { return &evd_morph_target_level; }
	virtual void init_collision_rules();
	virtual void update_ai_state();
	virtual vec3_t choose_patrol_point(int index);
	virtual void gib_body(bool gib);
	void play_periodic_sound(const char *name, int min, int max);	// 0x37a70: plays the sound every min to max seconds
	static evalue_def_t evd_morph_target_level;
	static evalue_def_t *last_evalue_def() { return &evd_morph_target_level; }
};

#endif
