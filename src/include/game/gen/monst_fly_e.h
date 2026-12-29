// monst_fly: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_FLY_E_H
#define GAME_MONST_FLY_E_H
#include "game/gen/monst_flying_e.h"

extern const char *classname_monst_fly;

class monst_fly_e : public monst_flying_e {	// size 0xf14
public:
	snd_element_t *sound;	// 0xef0
	bool alarmed;	// 0xef4, flies around alert_position
	float alarm_time;	// 0xef8, end of the alarm; later the time of death
	vec3_t alert_position;	// 0xefc
	float brightness;	// 0xf08, 0..255
	int morph_target_level;	// 0xf0c
	c_item_t *shader;	// 0xf10
	static monst_anim_set_t anims;	// 0x17f798
	monst_fly_e();
	virtual ~monst_fly_e();
	virtual const char *get_classname() { return classname_monst_fly; }
	virtual const char *get_default_name() { return classname_monst_fly; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *get_damage_effect_script(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void set_alpha(float alpha);
	virtual bool can_react_to_player_contact();
	virtual void update_ai_state();
	virtual bool is_ground_missing_ahead();
	virtual vec3_t choose_patrol_point(int index);
	virtual void receive_alert(const monst_alert_t *alert);
	virtual void handle_death(bool gib, bool in_front, int chance, int type);
	virtual void gib_body(bool gib);
	virtual void alert_nearby_monsters(const vec3_t &a1) {}
	virtual const char *get_anim_set_name() { return "fly_anims"; }
	virtual void finish_restore();
	virtual monst_anim_set_t *get_anim_set() { return &anims; }
	void draw_sprite();	// 0x36ad0
	virtual evalue_def_t *get_evalue_root() { return &evd_morph_target_level; }
	static evalue_def_t evd_morph_target_level;
	static evalue_def_t *last_evalue_def() { return &evd_morph_target_level; }
};

#endif
