// The game module object behind a global pointer of duke_base. The error texts of get_collision_plane_normal call the object "<game_globals>" and that
// function get_collision_plane_normal; every other name here is ours. Layout: constructor 0xe6760 and all accesses of the module.
#ifndef GAME_GAME_MODULE_T_H
#define GAME_GAME_MODULE_T_H
#include "game/game.h"
#include "game/player_stats.h"
class actor_camera_e;
class actor_player_e;
class camera_shake_e;
class def_pool_t;
class game_base_proc_t;
class game_material_t;
class game_state_t;
class ai_server_t;
class map_settings_e;

enum {	// definition files of get_def_pool
	DEF_PLAYER,
	DEF_MONSTERS,
	DEF_BOSSES,
	DEF_EXPLODERS,
	DEF_WEAPONS,
	DEF_EPISODES,
	DEF_EFFECTS,
	DEF_LOCAL,
	DEF_GFX_DEFAULTS,
	DEF_COUNT
};

// Message that the head-up display shows for some seconds.
struct hud_message_t {	// size 0x58
	char text[80];	// 0x0
	float time;	// 0x50: seconds left
	int unk_54;	// 0x54
};

class game_module_t {	// size at least 0xb4
public:
	bool initialized;	// 0x4
	game_base_proc_t *game;	// 0x8
	vprocess_t *process;	// 0xc
	game_state_t *state;	// 0x10
	vptrlist_t map_settings;	// 0x14: map_settings_e
	map_settings_e *current_settings;	// 0x28
	vptrlist_t materials;	// 0x2c: game_material_t
	int *no_decal_materials;	// 0x40: indices of the materials that take no decals
	int no_decal_count;	// 0x44
	dstring_t selected_save_name;	// 0x48
	bmem_manager mm;	// 0x4c: nodes of all lists
	c_item_t *defs[DEF_COUNT];	// 0x60
	bool is_replay_selection;	// 0x84
	bool use_horizontal_menu_navigation;	// 0x85
	vptrlist_t messages;	// 0x88: hud_message_t
	vptrlist_t force_areas;	// 0x9c: camera_shake_e
	int letterbox_count;	// 0xb0

	game_module_t();
	virtual ~game_module_t();
	game_base_proc_t *get_game() const { return game; }	// existence and name inferred: 0x15e50
	game_state_t *get_state() const { return state; }	// existence and name inferred: 0x12aa0
	void init();	// 0xe6930
	void create_game();	// 0xe6950
	void release_defs();	// 0xe69d0
	void shutdown();	// 0xe6a70
	void load_materials();	// 0xe6aa0
	void free_materials();	// 0xe6ca0
	ai_server_t *get_ai_server(entity_proc_t *server);	// 0xe6cf0
	def_pool_t *get_def_pool(int file);	// 0xe6d10: DEF_...
	int get_debug_level();	// 0xe6eb0: value of the console variable g_debug
	void add_map_settings(map_settings_e *settings);	// 0xe6f30: add
	void remove_map_settings(map_settings_e *settings);	// 0xe6f90: remove
	map_settings_e *get_map_settings(entity_proc_t *server);	// 0xe7020: settings of the map
	actor_player_e *get_local_player(entity_proc_t *server);	// 0xe7060: player at the local input
	actor_camera_e *find_actor_camera(entity_proc_t *server);	// 0xe70e0: camera
	void set_black_fade(float fade, bool show2, bool show3);	// 0xe7170: fade to black
	float get_black_fade();	// 0xe71b0: state of the fade
	void append_bounds_outline(object_e *object, const vec3_t &offset, edit_draw_command_t *commands, int *command_count, vec3_t *points, int *point_count, unsigned int color);	// 0xe71f0: edges of the bounding box
	unsigned char get_name_check(const char *name);	// 0xe7720: check value of a name, never 0
	void get_collision_plane_normal(object_e *object, vec3_t *normal);	// 0xe7780
	void get_no_decal_materials(int **materials, int *count);	// 0xe7850: materials without decals
	vec3_t get_decal_trace_end(entity_proc_t *server, const vec3_t &pos, const vec3_t &rot, float distance, game_material_t **material, tmatcher_t *match);	// 0xe7870
	bool has_episode_key(int episode);	// 0xe7c10: the player has the key of the episode
	void show_letterbox();	// 0xe7d00: letterbox on
	void hide_letterbox();	// 0xe7d70: letterbox off
	void get_gravity_force(object_e *object, vec3_t *gravity);	// 0xe7e00
	void set_boss_bar(int amount, const char *icon, int a3);	// 0xe7f10
	void set_boss_bar_value(int a1);	// 0xe7f30
	float get_effects_scale();	// 0xe7f40: level of the effects, 0.33 to 1
	int get_effects_level();	// 0xe8030: the same as 0, 1, 2
	int expand_localized_text(const char *text, char *out, int size);	// 0xe8070: replaces %impulse and ~file
	void append_impulse_bindings(const char *impulse, char **out);	// 0xe8240
	void append_text_file(const char *file, char **out);	// 0xe83d0
	const char *get_impulse_binding(const char *impulse, bool joystick);	// 0xe8480: key of an impulse
	float clip_ray_to_view_sides(const vec3_t &pos, const vec3_t &dir, float distance);	// 0xe8540
	void apply_joystick_force(float x, float y, float duration);	// 0xe89a0: force feedback
	void apply_camera_spring(vec3_t *result, const vec3_t &pos, const vec3_t &target, const vec3_t &old_target, float spring, float damp, float min_distance, float dt);	// 0xe8ab0
	entity_t *spawn_damage_effect(entity_t *object, vec3_t pos, vec3_t dir);	// 0xe8be0: blood
	void show_hud_message(const char *text, float time);	// 0xe8da0: show a message
	void update_hud_messages(float dt);	// 0xe8e80
	void clear_hud_messages(bool only_expired);	// 0xe8ef0
	void add_camera_shake(camera_shake_e *area);	// 0xe8f50: add
	void remove_camera_shake(camera_shake_e *area);	// 0xe8f90: remove
	void get_camera_shake(entity_proc_t *server, vec3_t *offset, vec3_t *rotation, vec3_t *roll);	// 0xe8fc0: sums of the force areas
	entity_t *spawn_unsaved_script(entity_proc_t *server, const char *script, const char *name);	// 0xe90e0
	entity_t *spawn_unsaved_entity(vprocess_t *server, const char *class_name, const char *name);	// 0xe9120
	int get_joystick_button(int button);	// 0xe9180
	int get_joystick_axis_step(int axis);	// 0xe91d0
	int get_world_episode(entity_proc_t *server, int *part, int *section);	// 0xe9240: of the map of a process
	int parse_map_location(const char *map, int *part, int *section);	// 0xe9270: episode, part and section out of a map name
	bool find_game_disc(const char *file, const char *volume, const char *drive);	// 0xe9340
	bool choose_screenshot_path(char *name, int name_size, char *path, int path_size);	// 0xe9560: free name for a picture
	bool move_screenshot(const char *from, const char *to);	// 0xe9600
};
extern game_module_t *game_module;

int has_game_module();	// int proven by the test in 0xe5dd0

#endif
