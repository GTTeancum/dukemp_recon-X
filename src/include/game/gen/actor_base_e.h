// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders, config/names.json lists the names that are ours.
#ifndef GAME_ACTOR_BASE_E_H
#define GAME_ACTOR_BASE_E_H
#include "game/game.h"

struct camera_shot_t;
struct damage_source_t;
class actor_proj_damage_e;
class monst_hovermech3_e;

// Text that floats above an object for a while; name ours.
struct popup_text_t {	// size 0x128
	bool local;	// 0x0: position is relative to the object
	vec3_t pos;	// 0x4
	float width;	// 0x10
	float height;	// 0x14
	ui_window_e *window;	// 0x18
	char text[256];	// 0x1c
	float alpha;	// 0x11c
	unsigned long color;	// 0x120
	float duration;	// 0x124
};

class actor_base_e;
struct attached_object_t {	// size 0xc, name ours
	actor_base_e *object;	// 0x0
	attached_object_t *prev;	// 0x4
	attached_object_t *next;	// 0x8
};

class actor_base_e : public object_e {	// size 0xa64
public:
	bool is_suspended;	// 0xa14
	bool use_rotated_collision;	// 0xa15
	actor_base_e *attachment_parent;	// 0xa18, the object this one is linked to (0x8b520)
	int block_countdown;	// 0xa1c
	attached_object_t *attached_objects;	// 0xa20
	struct projectile_list_t {	// size 0x2c; no object_list_t: it has a destructor of its own (0x8b190)
		vptrlist_t list;	// 0x0
		bmem_manager mm;	// 0x14
		vptrlist_t::node_t *pos;	// 0x28, position of the running loop
	} projectiles;	// 0xa24: they know this object
	vptrlist_t popups;	// 0xa50, of popup_text_t
	actor_base_e();
	virtual ~actor_base_e();
	virtual void c_handler();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void possessed();
	virtual void dropped();
	virtual void net_send_user_state(void *file) { store_user_state(file); }
	virtual void net_receive_user_state(void *file) { restore_user_state(file); }
	virtual void net_recv_update(bool);
	virtual bool clip_vector(object_e *, cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, vec4_t *, void **);
	virtual bool clip_point(object_e *, cdata_t *, const vec3_t &, const vec3_t &);
	virtual int refl_planes(object_e *, cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec4_t *, int);
	virtual void update_local_transforms();
	virtual void block(object_e *, object_e *);
	virtual vec3_t get_hit_sphere(float *radius)
	{
		*radius = mass.bsphere.radius;
		return get_world_pos();
	}	// slot 94
	virtual void suspend_gameplay();	// slot 95
	virtual void resume_gameplay();	// slot 96
	virtual void move_to_server(entity_proc_t *new_server);	// slot 97: moves it to another server
	virtual void set_dimensions(const vec3_t &size);	// slot 98
	virtual void get_camera_shot(camera_shot_t *shot);	// slot 99
	virtual vec3_t get_world_velocity();	// slot 100
	virtual void take_damage_from_hit(int type, float damage, const damage_source_t *source);	// slot 101
	virtual void take_damage(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner) {}	// slot 102; a3 is a const vec3_t &
	virtual const char *get_damage_effect_script(float *a1) { return 0; }	// slot 103
	virtual void on_bullet_hit(entity_t *entity) {}	// slot 104
	virtual void find_ground_position(vec3_t *out, vec3_t from);	// slot 105
	virtual void handle_net_message(unsigned char message) {}	// slot 106
	void add_fired_projectile(actor_proj_damage_e *projectile);	// 0x8ba80
	void remove_fired_projectile(actor_proj_damage_e *projectile);	// 0x8bab0
	bool has_fired_projectile(actor_proj_damage_e *projectile);	// 0x8bae0: known already
	void clear_projectile_shooters();	// 0x8bb20: the projectiles forget this object
	void alert_monsters(float distance);	// 0x8bb60
	float get_blast_distance(vec3_t pos, object_e *object, float radius);	// 0x8bc30
	popup_text_t *create_popup();	// 0x8bfc0
	void remove_popup(popup_text_t *entry);	// 0x8c030
	void link_attachment(actor_base_e *entity);	// 0x8b520: attaches it to this object
	void unlink_attachment(actor_base_e *entity);	// 0x8b580: detaches it
};

#endif
