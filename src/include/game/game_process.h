// The process of the game (name "game_base_proc"); only the members that other files of the module use. The class name is derived from
// the process name, the member names are ours.
#ifndef GAME_GAME_PROCESS_H
#define GAME_GAME_PROCESS_H
#include "game/game.h"
class ai_server_t;
class script_entity_e;

// Something to load, one after the other. Names ours.
struct map_request_t {	// size 0x20
	int step;	// 0x0
	int kind;	// 0x4: 0 map, 1 saved game, 2 demo, 3 new game
	bool screen;	// 0x8: with the screen for loading
	bool wait;	// 0x9
	bool restart;	// 0xa
	bool quick;	// 0xb
	int unk_c;	// 0xc
	dstring_t name;	// 0x10
	int difficulty;	// 0x14
	int episode;	// 0x18
	int part;	// 0x1c
};

class game_base_proc_t : public game_proc_t {	// size 0x5c8, vtable 0x145b10
public:
	int mode;	// 0xc8
	int next_mode;	// 0xcc
	int mode_after;	// 0xd0: follows next_mode
	vptrlist_t requests;	// 0xd4: map_request_t
	int mini_console_rows;	// 0xe8
	entity_proc_t *world;	// 0xec
	entity_proc_t *connected_world;	// 0xf0
	vptrlist_t maps;	// 0xf4: entity_proc_t, the maps that are loaded
	vptrlist_t old_maps;	// 0x108: entity_proc_t, the maps to unload, name ours
	bmem_manager mm;	// 0x11c: nodes of both lists
	char kept_maps[1024];	// 0x130: names one after the other
	void *spawn_request;	// 0x530: request for the player (srv_spawn_request)
	unsigned char map_entry_step;	// 0x534
	int map_reload_mode;	// 0x538
	bool maps_asleep;	// 0x53c
	bool restore_view;	// 0x53d: the game was visible below the menu
	dstring_t map_name;	// 0x540: argument of the command map
	int map_difficulty;	// 0x544
	double timer;	// 0x548: argument of sys_get_timedelta
	snd_element_t *theme;	// 0x550: music of the menu
	dstring_t menu_command;	// 0x554: opens the menu of the next mode
	bool wait_after_load;	// 0x558
	dstring_t delete_name;	// 0x55c: the saved game to delete, name ours
	bool name_asked;	// 0x560: the player was asked for the name of the game
	bool restart_game;	// 0x561: the window for the name of a new game starts the game, name ours
	bool menu_after_screenshot;	// 0x562
	bool checkpoint_after_screenshot;	// 0x563
	bool console_commands_enabled;	// 0x564: the console takes commands (0x9ef61)
	void *demo_file;	// 0x568: file of the demo
	bool paused;	// 0x56c: the demo is played, not recorded (0xe35c0)
	dstring_t last_demo_command;	// 0x570
	dstring_t help_message;	// 0x574: text on the screen, name ours
	float help_time;	// 0x578
	bool help_pause;	// 0x57c
	float help_fade;	// 0x580
	dstring_t message_text;	// 0x584: window with a question; names of these members are ours
	dstring_t message_yes;	// 0x588
	dstring_t message_no;	// 0x58c
	dstring_t message_key;	// 0x590: key that means yes
	dstring_t message_yes_command;	// 0x594
	dstring_t message_no_command;	// 0x598
	dstring_t shot_name;	// 0x59c: arguments of the command screenshot
	int shot_width;	// 0x5a0
	int shot_height;	// 0x5a4
	script_entity_e *skipable_script;	// 0x5a8: running script that the player can skip, name ours
	ai_server_t *ai_server;	// 0x5ac
	float pointer_time;	// 0x5b0: until the mouse pointer is invisible
	float credits_start_time;	// 0x5b4: time when the credits began
	rect_t pointer_coords;	// 0x5b8: of the window of the mouse pointer
	game_base_proc_t();
	virtual ~game_base_proc_t();	// 0xe08f0
	virtual void handler();	// 0xe0c80
	virtual void system();	// 0xe1750
	virtual server_t *world_alloc(const char *name);	// 0xe38a0
	virtual void world_free(server_t *map);	// 0xe39d0
	virtual void update_mini_console();	// slot 6, 0xe14c0: rows of the small console
	virtual void update_help_message();	// slot 7, 0xe52f0
	virtual void update_pointer_fade(float dt);	// slot 8, 0xe1600: fades the mouse pointer
	virtual void process_map_requests();	// slot 9, 0xe57f0
	virtual void release_maps(entity_proc_t *keep);	// slot 10, 0xe3b00: free all maps but this one
	void set_mode_after(int mode);	// 0xe0b00
	void set_world(entity_proc_t *map);	// 0xe0b10
	void create_windows();	// 0xe0b30
	void check_cheats();	// 0xe13d0
	void cheat_message();	// 0xe1470
	void finish();	// 0xe1790
	void quit();	// 0xe17e0
	bool store_progress();	// 0xe18b0
	void record(int mode, const char *name);	// 0xe3060
	void leave_map(int mode);	// 0xe3370
	void save_checkpoint(const hbmp_t *picture);	// 0xe33e0
	void cmd_map();	// 0xe3b70
	void cmd_load();	// 0xe3d60
	void cmd_new();	// 0xe3eb0
	void cmd_record();	// 0xe3f30
	void cmd_play();	// 0xe3f90
	void cmd_exit();	// 0xe4040
	void cmd_give();	// 0xe4090
	void cmd_pause();	// 0xe4160
	void cmd_escape();	// 0xe4200
	void cmd_skip();	// 0xe4320
	void cmd_help();	// 0xe4360
	void cmd_save(bool ask);	// 0xe43c0
	void cmd_quickload();	// 0xe4520
	void cmd_restart();	// 0xe4670
	void cmd_screenshot();	// 0xe47c0
	void cmd_credits();	// 0xe4850
	void cmd_nuke_crash();	// 0xe4880
	void cmd_camera();	// 0xe48b0
	void show_panel();	// 0xe4a80
	void hide_panel();	// 0xe4ab0
	void cmd_letterbox();	// 0xe4ae0
	void cmd_overkill();	// 0xe4b20
	void show_view(bool always);	// 0xe4eb0
	void show_nuke();	// 0xe4f10
	void show_menu(bool always);	// 0xe4f20
	void save_picture();	// 0xe5000
	int nuke_state(bool *visible, bool *ready);	// 0xe5040
	void nuke_done();	// 0xe50a0
	void nuke_start();	// 0xe50d0
	void show_map_info();	// 0xe5100
	void play_theme();	// 0xe5190
	void stop_theme();	// 0xe51f0
	void start_game(int kind, int a2, bool screen, bool wait, const char *name, int difficulty, int episode, int part, bool restart, bool quick);	// 0xe56f0
	entity_proc_t *server_load(const char *name, void *file);	// 0xe1b00
	void reload_map();	// 0xe1ca0
	entity_proc_t *spawn_map(int mode, const char *name);	// 0xe1dc0
	entity_proc_t *load_game(int a1, const char *name, int episode, int part, int difficulty, bool restart, bool quick);	// 0xe2640
	entity_proc_t *new_episode(int mode, int skill);	// 0xe2fd0
	entity_proc_t *play(int mode, const char *name);	// 0xe31f0
	void next_demo(bool next, bool wait);	// 0xe3660
	void ask(const char *text, const char *yes, const char *no, const char *yes_command, const char *no_command, const char *key, int mode);	// 0xe5220
	void enter_map();	// 0xe1e80: steps of map_entry_step
	void precache(entity_proc_t *map);	// 0xe4bd0
	bool close_top();	// 0xe5610
	void set_next_mode(int mode);	// 0xe0ae0
	const char *find_unused_save_name();	// 0xe1810: name for a new game
	void hide_help_message();	// 0xe52d0: ends the help message
	void set_view_object(object_e *view);	// 0xe55d0: sound and view of this object

	bool save_progress(bool force);	// 0xe1930: save the game at the start of a map
	void save_map_state(entity_proc_t *map, void *file);	// 0xe1a00: save the state of a map, 0: of all
	entity_proc_t *change_map(int mode, const char *map);	// 0xe2520: load a map
	void queue_map_release(entity_proc_t *map, bool a2);	// 0xe3970
	void set_maps_asleep(bool a1);	// 0xe4a20
	void set_help_message(const char *text, float time, bool pause);	// 0xe52a0: show a help message
	void close_demo();	// 0xe35c0: frees demo_file
	void play_title_music();	// 0xe5190: plays the title music
};

#endif
