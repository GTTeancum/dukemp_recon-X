// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_BASE_E_H
#define GAME_MONST_BASE_E_H
#include "game/gen/actor_game_fielder_e.h"
#include "game/monst_types.h"

class actor_player_e;
class particles_e;
class monst_talker_mgr_e;
extern const char *classname_actor_gibs, *classname_monst_gatoroid3;

// Base of all monsters. Values from the .def file have its names.
class monst_base_e : public actor_game_fielder_e {	// size 0xee0
public:
	monst_flags_t flags;	// 0xb7c
	int corpse_remove_frames;	// 0xb80, frames until the corpse is removed, or -1
	float health;	// 0xb84
	float health_reward;	// 0xb88
	float max_health;	// 0xb8c
	float morph_health;	// 0xb90
	int state;	// 0xb94
	int field_b98;	// 0xb98
	int monst_type;	// 0xb9c
	float alert_time;	// 0xba0
	float damage_ranged;	// 0xba4
	float damage_melee;	// 0xba8
	float ranged_dist;	// 0xbac
	float melee_dist;	// 0xbb0
	float aim_delay;	// 0xbb4
	float aim_ready_time;	// 0xbb8, a time
	float idle_delay;	// 0xbbc
	float idle_time;	// 0xbc0
	float melee_hit_delay;	// 0xbc4
	float melee_sound_delay;	// 0xbc8
	float attack_rate;	// 0xbcc
	float next_attack_time;	// 0xbd0
	actor_player_e *player;	// 0xbd4
	bool always_awake;	// 0xbd8
	bool specify_path;	// 0xbd9
	int field_bdc;	// 0xbdc
	float next_state_time;	// 0xbe0
	float state_change_time;	// 0xbe4
	float think_time;	// 0xbe8
	float walking_speed;	// 0xbec
	float medium_speed;	// 0xbf0
	float running_speed;	// 0xbf4
	float vision_dist;	// 0xbf8
	float vision_ang;	// 0xbfc
	float eye_height;	// 0xc00
	int death_type;	// 0xc04
	float scale;	// 0xc08
	float attack_speed;	// 0xc0c
	float move_speed;	// 0xc10
	float anim_speed;	// 0xc14
	float next_turn_time;	// 0xc18
	float fade_time;	// 0xc1c
	float fade_rate;	// 0xc20
	vec3_t *path_point;	// 0xc24
	unsigned int path_point_count;	// 0xc28
	int path_type;	// 0xc2c
	int path_index;	// 0xc30
	int path_step;	// 0xc34, 1 or -1
	float travel_speed;	// 0xc38
	vec3_t velocity;	// 0xc3c
	vec3_t destination;	// 0xc48
	vec3_t home;	// 0xc54
	int next_anim;	// 0xc60
	int sent_anim;	// 0xc64
	int anim;	// 0xc68
	int received_anim;	// 0xc6c
	int hurt_anim;	// 0xc70
	skmod_control_t anim_handle;	// 0xc74
	skmod_control_t hurt_anim_handle;	// 0xc78
	float hurt_anim_weight;	// 0xc7c
	snd_element_t *squish_sound;	// 0xc80
	snd_element_t *morph_down_sound;	// 0xc84
	snd_element_t *morph_up_sound;	// 0xc88
	snd_element_t *morph_down_sound2;	// 0xc8c, from the .def file
	snd_element_t *morph_up_sound2;	// 0xc90, from the .def file
	snd_element_t *hyper_sound;	// 0xc94
	snd_element_t *vapor_sound;	// 0xc98
	snd_element_t *swipe_sound;	// 0xc9c
	char (*spawnscript)[64];	// 0xca0
	int spawnscript_count;	// 0xca4
	vec3_t obstacle_origin;	// 0xca8
	vec3_t knock_back;	// 0xcb4
	pin_t dead;	// 0xcc0
	monst_delayed_event_t events[5];	// 0xd28
	int event_first;	// 0xdb4
	int event_count;	// 0xdb8
	int event_free;	// 0xdbc
	monst_morph_t *morph;	// 0xdc0
	monst_base_e *morph_partner;	// 0xdc4
	c_item_t *morph_shader;	// 0xdc8
	sprite_t *morph_glow;	// 0xdcc
	int morph_uid;	// 0xdd0
	monst_hyper_t *hyper_mode;	// 0xdd4
	float punch_flash_time;	// 0xdd8
	vec3_t punch_flash_pos;	// 0xddc
	monst_sounds_t sounds;	// 0xde8
	monst_talker_mgr_e *talker_mgr;	// 0xed4
	monst_gun_light_t *gun_light;	// 0xed8
	damage_effect_t *damage_effect;	// 0xedc
	monst_base_e();
	virtual ~monst_base_e();
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual void edit_init();
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void post_init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void suspend_gameplay();
	virtual void resume_gameplay();
	virtual vec3_t get_world_velocity();
	virtual void take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *get_damage_effect_script(float *) { return "scripts/particles/damage_blood.sc"; }
	virtual void handle_net_message(unsigned char message);
	virtual void handle_ai_request(double time, unsigned char type);
	virtual void load_model();
	virtual void load_attachments();
	virtual void set_alpha(float alpha);
	virtual void load_dimensions();	// slot 143
	virtual void init_collision_rules();	// slot 144
	virtual bool can_react_to_player_contact() { return health > 0.0f; }	// slot 145
	virtual bool vf_146()
	{
		if (anim && anim != 1 && anim != 13 && anim != 15) {
			return false;
		} else {
			return true;
		}
	}	// slot 146
	virtual void think();	// slot 147
	virtual void send_animation_state();	// slot 148
	virtual void update_ai_state();	// slot 149
	virtual void update_alert_ai();	// slot 150
	virtual void update_combat_fallback();	// slot 151
	virtual void update_attack_ai();	// slot 152
	virtual void handle_player_behind();	// slot 153
	virtual void update_passive_ai();	// slot 154
	virtual void finish_turn();	// slot 155
	virtual bool is_player_above();	// slot 156
	virtual bool is_player_below();	// slot 157
	virtual bool is_point_in_front(const vec3_t &point);	// slot 158
	virtual bool is_directly_above_or_below(const vec3_t &point);	// slot 159
	virtual bool overlaps_bounds(object_e *object);	// slot 160
	virtual bool can_see_object(object_e *object);	// slot 161
	virtual bool can_turn();	// slot 162
	virtual bool is_forward_blocked();	// slot 163
	virtual bool is_ground_missing_ahead();	// slot 164
	virtual void handle_drop_ahead();	// slot 165
	virtual void handle_obstacle_ahead();	// slot 166
	virtual void check_ground_slope();	// slot 167
	virtual void update_state_animation();	// slot 168
	virtual void vf_169();	// slot 169
	virtual void select_stand_anim();	// slot 170
	virtual void select_walk_anim();	// slot 171
	virtual void select_turn_anim();	// slot 172
	virtual void select_death_anim();	// slot 173
	virtual void select_run_anim();	// slot 174
	virtual void update_attack_state();	// slot 175
	virtual void select_morph_anim();	// slot 176
	virtual void select_hyper_anim();	// slot 177
	virtual void select_jump_anim();	// slot 178
	virtual void select_chopper_exit_anim();	// slot 179
	virtual bool can_play_hurt_anim();	// slot 180
	virtual bool has_reached_point(const vec3_t *point) = 0;	// slot 181
	virtual void set_destination(const vec3_t &point) = 0;	// slot 182
	virtual void set_travel_velocity(float speed) = 0;	// slot 183
	virtual vec3_t choose_patrol_point(int index) = 0;	// slot 184
	virtual void update_movement();	// slot 185
	virtual void launch_ranged_attack() {}	// slot 186
	virtual void strike_melee() {}	// slot 187
	virtual void explode_on_gib() {}	// slot 188
	virtual void drop_items();	// slot 189
	virtual void receive_alert(const monst_alert_t *alert);	// slot 190
	virtual void apply_damage_event(int type, float damage, const vec3_t &dir, int how, entity_t *who);	// slot 191
	virtual void handle_death(bool gib, bool in_front, int chance, int type);	// slot 192
	virtual void remove_corpse();	// slot 193
	virtual void gib_body(bool gib);	// slot 194
	virtual bool try_stand_up();	// slot 195
	virtual bool try_crouch();	// slot 196
	virtual void alert_nearby_monsters(const vec3_t &position);	// slot 197
	virtual void reset_animation();	// slot 198
	virtual void on_anim_start(int anim);	// slot 199
	virtual void update_animation();	// slot 200
	virtual void on_anim_end(int anim);	// slot 201
	virtual bool can_change_anim(int new_anim);	// slot 202
	virtual int choose_transition_anim();	// slot 203
	virtual const char *get_anim_set_name();	// slot 204
	virtual void finish_restore();	// slot 205
	virtual monst_anim_set_t *get_anim_set() = 0;	// slot 206
	virtual void handle_monster_event(int event, const monst_event_t *data);	// slot 207
	virtual void update_morph();	// slot 208
	virtual void request_morph();	// slot 209
	virtual void begin_morph_out(monst_base_e *other);	// slot 210
	virtual void begin_morph_in();	// slot 211
	virtual void update_hyper_mode();	// slot 212
	virtual void begin_hyper_mode();	// slot 213
	// Turning on the spot, or about to. Existence and name inferred: tested together everywhere.
	bool is_turning() const { return anim == 13 || anim == 14 || state == 12 || state == 13; }
	// The one-byte message code lies in a slot of four bytes, like an inlined parameter (0x2d420, 0x2f3f0). Name ours.
	void send_byte(unsigned char n) { net_send(&n, sizeof(n), true); }
	// Existence and name inferred: vec3_t::set is called in 0x2ebb0, which needs a call one level deeper.
	void stop() { vec3_t &v = velocity; travel_speed = 0.0f; v.set(0.0f, 0.0f, 0.0f); }

	// The animation of standing alert. Existence and name inferred: seven times in 0x33730.
	int get_ready_anim() { return get_classname() == classname_monst_gatoroid3 ? 7 : 6; }
	float get_scale() const { return scale; }	// existence and name inferred: 0x23920
	void set_alert_time(float time, bool set);	// 0x2ea30
	void settle_on_ground();	// 0x305b0
	bool can_fit_at(const vec3_t &position);	// 0x30690
	void start_knockback(vec3_t direction, int speed);	// 0x2f1b0
	void update_knockback();	// 0x2f210
	void schedule_event(float delay, int event, const monst_event_t *data);	// 0x33d50
	monst_delayed_event_t *alloc_event();	// 0x33da0
	void free_event(int n, int prev);	// 0x33df0
	void update_events();	// 0x33e60
	entity_t *spawn_morph_target();	// 0x347a0
	void unlink_morph_partner();	// 0x34c20
	void update_hyper_particles();	// 0x34e30
	void draw_hyper_particles(const vec3_t &camera);	// 0x34e70
	void init_hyper_particles();	// 0x34f60
	void emit_hyper_sparks(int count, vec3_t position);	// 0x35120
	void emit_hyper_smoke(int count, vec3_t position);	// 0x35330
	float scale_hyper_delay(float time);	// 0x35420
	void random_on_sphere(vec3_t *position, float radius);	// 0xcc040, folded with that of electric_effect_t
	virtual evalue_def_t *get_evalue_root() { return &evd_path_point; }
	static evalue_def_t evd_rotation, evd_always_awake, evd_specify_path, evd_path_type, evd_spawnscript, evd_path_point;
	static evalue_def_t *last_evalue_def() { return &evd_path_point; }
};

class monst_anim_set_t : public anim_set_t {	// size 0x20
public:
	virtual int find_id(const char *name)
	{
		int i = 0;
		while (i < MONST_ANIM_COUNT) {
			if (stricmp(name, monst_anim_names[i++]) == 0)
				return i - 1;
		}
		return -1;
	}
};

#endif
