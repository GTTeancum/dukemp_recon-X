// babe: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_BABE_E_H
#define GAME_BABE_E_H
#include "game/gen/activated_item_e.h"

extern const char *classname_babe;

class babe_e : public activated_item_e {	// size 0xe60
public:
	int model;	// 0xda0
	int skin;	// 0xda4
	pin_t activated_pin;	// 0xda8
	int rescue_state;	// 0xe10
	snd_element_t *voice_sound;	// 0xe14
	snd_element_t *container_open_sound;	// 0xe18
	skmod_anim_t *bound_anim;	// 0xe1c
	skmod_anim_t *release_anim;	// 0xe20
	skmod_anim_t *dance_anims[2];	// 0xe24: the two dances
	skmod_anim_t *babe_idle_anim;	// 0xe2c
	skmod_control_t babe_anim_control;	// 0xe30
	skmod_anim_t *container_open_anim;	// 0xe34
	skmod_anim_t *container_open_loop;	// 0xe38
	c_item_t *container_model;	// 0xe3c
	skmod_control_t container_anim_control;	// 0xe40
	unsigned int container_fx_part;	// 0xe44: the part with the effect of the container
	float container_fx_brightness;	// 0xe48
	c_item_t *beep_shader;	// 0xe4c
	float beep_brightness;	// 0xe50
	float next_beep_time;	// 0xe54
	snd_element_t *beep_sound;	// 0xe58
	float release_time;	// 0xe5c
	babe_e();
	virtual ~babe_e();
	virtual const char *get_classname() { return classname_babe; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_babe; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void handle_ai_request(double time, unsigned char type);
	virtual void activate_item(entity_t *user);
	void play_voice(int index, bool positional);	// 0x60b80
	void set_babe_animation(skmod_anim_t *data, bool loop);	// 0x60c30
	void open_container(bool at_end);	// 0x60de0
	virtual evalue_def_t *get_evalue_root() { return &evd_skin; }
	static evalue_def_t evd_rotation, evd_model, evd_skin;
	static evalue_def_t *last_evalue_def() { return &evd_skin; }
};

#endif
