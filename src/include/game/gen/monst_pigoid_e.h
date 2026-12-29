// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_MONST_PIGOID_E_H
#define GAME_MONST_PIGOID_E_H
#include "game/gen/monst_ground_e.h"
#include "game/gen/actor_proj_bullet_e.h"	// bullet_hit_t
#include "game/particle_system.h"

class boss_porkchopper_e;
class actor_debris_e;

// The attacks a pigoid goes through in turn; names ours.
struct pigoid_attack_t {	// size 0x8
	bool kneel;	// 0x0
	int shots;	// 0x4
};

class pigoid_attacks_t {	// size 0x60
public:
	enum { MAX_ATTACKS = 10 };
	pigoid_attack_t list[MAX_ATTACKS];	// 0x0
	int shots;	// 0x50, left of the current attack
	bool burst;	// 0x54
	bool kneel;	// 0x55
	bool again;	// 0x56
	int count;	// 0x58
	int current;	// 0x5c
	pigoid_attacks_t()
	{
		for (int i = 0; i < MAX_ATTACKS; i++) {
			list[i].kneel = false;
			list[i].shots = 1;
		}
		current = 0;
		count = 1;
		shots = 1;
		burst = false;
		kneel = false;
		again = false;
	}
	void select(int i)
	{
		current = i < 0 ? 0 : i < MAX_ATTACKS ? i : MAX_ATTACKS - 1;
		shots = list[current].shots;
		if (shots > 1)
			burst = true;
		else
			burst = false;
		again = false;
		kneel = list[current].kneel;
	}
	void next()
	{
		if (--shots > 0) {
			again = true;
		} else {
			current++;
			if (current >= count)
				current = 0;
			select(current);
		}
	}
};

class monst_pigoid_e : public monst_ground_e {	// size 0x135c
public:
	boss_porkchopper_e *chopper;	// 0xee0, the helicopter this one rides on
	bool seat_moved;	// 0xee4
	bullet_hit_t hits[3];	// 0xee8, what is in the line of fire
	int hit_count;	// 0xf0c
	particle_system_t pee;	// 0xf10
	float gravity_scale;	// 0x11d8
	vec3_t pee_gravity;	// 0x11dc
	float next_drop_time;	// 0x11e8
	snd_element_t *fire_sound;	// 0x11ec
	snd_element_t *cock_sound;	// 0x11f0
	pigoid_attacks_t attacks;	// 0x11f4
	float muzzle_low;	// 0x1254, kneeling
	float muzzle_high;	// 0x1258
	float muzzle_y;	// 0x125c
	float notice_time;	// 0x1260
	bool noticed;	// 0x1264
	bool riding;	// 0x1265
	bool jumped;	// 0x1266
	bool from_chopper;	// 0x1267
	bool landed;	// 0x1268
	actor_debris_e *casing;	// 0x126c
	vec3_t casing_offset;	// 0x1270
	vec3_t casing_offset_high;	// 0x127c
	vec3_t casing_offset_low;	// 0x1288, kneeling
	float casing_side;	// 0x1294
	c_item_t *flash_shader;	// 0x1298
	vec3_t flash_vertices[6];	// 0x129c
	vec2_t flash_uv[6];	// 0x12e4
	unsigned long flash_colors[6];	// 0x1314
	bool flash;	// 0x132c
	float flash_alpha;	// 0x1330
	float flash_rate;	// 0x1334
	vec3_t flash_position_high;	// 0x1338
	vec3_t flash_position_low;	// 0x1344, kneeling
	vec3_t flash_position;	// 0x1350
	static int num_attacks;	// 0x17f684
	static monst_anim_set_t anims;	// 0x17f688
	monst_pigoid_e();
	virtual ~monst_pigoid_e();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void think();
	virtual void send_animation_state();
	virtual void update_ai_state();
	virtual void update_combat_fallback();
	virtual void update_attack_ai();
	virtual void update_passive_ai();
	virtual void update_state_animation();
	virtual void select_stand_anim();
	virtual void update_attack_state();
	virtual void select_chopper_exit_anim();
	virtual bool can_play_hurt_anim();
	virtual void receive_alert(const monst_alert_t *alert);
	virtual void handle_death(bool gib, bool in_front, int chance, int type);
	virtual void remove_corpse();
	virtual bool try_stand_up();
	virtual bool try_crouch();
	virtual void on_anim_start(int anim);
	virtual const char *get_anim_set_name() { return "pigoid_anims"; }
	virtual void finish_restore();
	virtual monst_anim_set_t *get_anim_set() { return &anims; }
	virtual void handle_monster_event(int event, const monst_event_t *data);
	virtual bool vf_214();	// slot 214
	virtual void emit_pee_drop(float now);	// slot 215
	virtual void schedule_cock_sound();	// slot 216
	virtual void eject_casing();	// slot 217
	void update_ranged_sequence();	// 0x24920
	bool check_line_of_fire();	// 0x25520
	void update_muzzle_flash();	// 0x25bc0
	void draw_muzzle_flash();	// 0x25c40
	void board_chopper(boss_porkchopper_e *new_chopper);	// 0x25ff0
	void align_to_chopper_seat();	// 0x26120
};

#endif
