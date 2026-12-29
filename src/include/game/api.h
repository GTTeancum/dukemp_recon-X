// Prototypes of engine calls whose declaration is not proven by debug information: argument words and return use derived from
// all call sites in duke_base; parameter types are ours. Move to the matching p3/if_*.h once a second source confirms them.
#ifndef GAME_API_H
#define GAME_API_H
#include "p3/p3_types.h"

class ui_window_e;
struct ui_event_t;
typedef int (*ui_ctrl_proc_t)(ui_event_t *);	// what the pressed control means for the menus (name ours)
struct decal_params_t;
struct skmod_anim_t;	// loaded animation (skmod.cpp)
typedef unsigned int skmod_control_t;	// animation running on a model instance, 0: none (skmod: the one played last)
typedef int skmod_pose_t;	// pose set by the program, 0: none
struct phys_constraint_t;	// constraint between two objects (name ours)

// Keys and what they are bound to; layout from src/include/prism3d/cmd.h.
struct impulse_t {	// size 0x54
	char unk_0[64];
	char alias[16];	// 0x40
	int refs;	// 0x50
};

struct trigger_t {	// size 0x240
	char key[16];	// 0x0: name of the key alone
	char name[48];	// 0x10: without the device
	void *binding_targets[5];
	bool archive_impulse_bindings[4];
	float axis[9];	// 0x58
	int buttons[32];	// 0x7c, size not proven
	char unk_fc[320];
	bool has_force;	// 0x23c
};

P3_IF(void, message, (const char *, ...));
P3_IF(void, warning, (const char *, ...));
P3_IF(void, error, (const char *, ...));

P3_IF(void, spawn_search, (const char *, ...));
P3_IF(entity_t *, spawn_search_get, ());
P3_IF(float, inp_impulse_value, (int, int));
P3_IF(impulse_t *, inp_impulse_get, (int));
P3_IF(trigger_t *, inp_trigger, (int));
P3_IF(trigger_t *, inp_trigger_impulsealias, (const char *, int, trigger_t *));
P3_IF(int, inp_joy_get_count, ());
P3_IF(bool, inp_joy_get_name, (int, char *, int));
P3_IF(void, bind_add_imp, (const char *, const char *, int, bool));
P3_IF(bool, bind_del_impulsealias, (const char *, int));
P3_IF(bool, bind_del_impulsealias_rng, (const char *, int, int, int));
P3_IF(void, inp_add_constant_force, (int, int, int, float));
P3_IF(double, sys_get_timedelta, (double *));
P3_IF(void, spawn_search_stop, ());
P3_IF(bool, spawn_set_pin, (const char *, unsigned long, unsigned long, long));

P3_IF(void, snd_play, (snd_element_t *));
P3_IF(void, snd_apply, ());
P3_IF(void, snd_stop, (snd_element_t *));
P3_IF(void, snd_delete, (snd_element_t *));
P3_IF(void, snd_pause, (snd_element_t *));
P3_IF(void, snd_resume, (snd_element_t *));
P3_IF(snd_element_t *, snd_new, (const char *, unsigned int, entity_proc_t *));
P3_IF(void, snd_position, (snd_element_t *, const vec3_t &));
P3_IF(void, snd_distances, (snd_element_t *, float, float));
P3_IF(void, snd_volume, (snd_element_t *, float));
P3_IF(void, snd_rate, (snd_element_t *, float));
P3_IF(bool, snd_playing, (snd_element_t *));
P3_IF(bool, snd_paused, (snd_element_t *));

P3_IF(void, srv_kill, (entity_proc_t *, entity_t *));
P3_IF(entity_t *, srv_spawn_script, (entity_proc_t *, const char *, const char *));
P3_IF(entity_t *, srv_spawn_entity, (entity_proc_t *, const char *, const char *));
P3_IF(void, srv_replicate, (entity_proc_t *, entity_t *));
P3_IF(entity_t *, srv_spawn_child_script, (entity_proc_t *, const char *, const char *, bool));
P3_IF(entity_t *, srv_spawn_script_ex, (entity_proc_t *, const char *, const char *, ent_role_t, ent_role_t));

P3_IF(cvar_t *, cvar_get, (const char *));
P3_IF(void, srv_insert, (entity_proc_t *, entity_t *));
P3_IF(void, srv_remove, (entity_proc_t *, entity_t *));
P3_IF(bool, cmd_execute, (const char *));
P3_IF(int, cmd_argc, ());
P3_IF(char **, cmd_argv, ());
P3_IF(entity_t *, wm_get_object, (int));
P3_IF(entity_t *, wm_get_input, (int));
P3_IF(double, sys_get_time, ());
P3_IF(float, sys_rand, ());
P3_IF(void, sys_unregister_var, (const char *));
P3_IF(void, lcl_api_release, ());
P3_IF(vprocess_t *, process_get, (const char *));
P3_IF(void, process_add, (vprocess_t *, unsigned int, unsigned int, void (*)(vprocess_t *)));
P3_IF(void, rend_projection_get, (float *, float *, float *));

P3_IF(unsigned int, skmod_copy_mesh, (c_item_t *, int, void *, unsigned int));
P3_IF(vdatalist_t *, phys_collide_history, (entity_proc_t *));
P3_IF(colldesc_t *, phys_ray_test, (entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *, tmatcher_t *));
P3_IF(colldesc_t *, phys_bound_test, (entity_proc_t *, const vec3_t &, const vec3_t &, const vec3_t &, tmatcher_t *, tmatcher_t *));
P3_IF(bool, phys_bound_collide, (entity_proc_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, tmatcher_t *, tmatcher_t *));
P3_IF(bool, phys_ray_collide, (entity_proc_t *, const vec3_t &, const vec3_t &, vec3_t *, tmatcher_t *, tmatcher_t *));
P3_IF(phys_constraint_t *, phys_constraint_create, (entity_proc_t *, int, entity_t *, entity_t *));
P3_IF(void, phys_constraint_delete, (entity_proc_t *, phys_constraint_t *));

P3_IF(c_item_t *, skmod_alloc, (const char *, const char **, int));
P3_IF(void, skmod_free, (c_item_t *));
P3_IF(void, skmod_draw, (c_item_t *));
P3_IF(double, skmod_get_time, ());
P3_IF(skmod_anim_t *, skmod_load_animation, (const char *));
P3_IF(bool, skmod_unload_animation, (skmod_anim_t *));
P3_IF(skmod_control_t, skmod_add_animation, (c_item_t *, skmod_anim_t *));
P3_IF(void, skmod_remove_anim, (c_item_t *, skmod_control_t));
P3_IF(void, skmod_release_anim, (c_item_t *, skmod_control_t));
P3_IF(bool, skmod_anim_finished, (c_item_t *, skmod_control_t));
P3_IF(void, skmod_anim_priority, (c_item_t *, skmod_control_t, double));
P3_IF(void, skmod_set_anim_parm, (c_item_t *, skmod_control_t, int, double));
P3_IF(double, skmod_get_anim_parm, (c_item_t *, skmod_control_t, int));
P3_IF(skmod_pose_t, skmod_open_pose, (int));
P3_IF(void, skmod_close_pose, (skmod_pose_t));
P3_IF(void, skmod_set_pose_bone_name, (skmod_pose_t, int, const char *));
P3_IF(void, skmod_copy_pose_bones, (skmod_pose_t, c_item_t *));
P3_IF(void, skmod_set_pose_rotation, (skmod_pose_t, int, const vec3_t &, int));
P3_IF(skmod_control_t, skmod_add_pose_animation, (c_item_t *, skmod_pose_t, double));
P3_IF(void, skmod_rmv_pose_animation, (c_item_t *, skmod_control_t));
P3_IF(int, skmod_get_part_count, (c_item_t *));
P3_IF(int, skmod_get_part_index, (c_item_t *, const char *));
P3_IF(const char *, skmod_get_part_name, (c_item_t *, int));
P3_IF(bool, skmod_get_part_visible_by_name, (c_item_t *, const char *));
P3_IF(bool, skmod_get_part_visible, (c_item_t *, int));
P3_IF(void, skmod_set_part_visible, (c_item_t *, int, bool));
P3_IF(void, skmod_set_part_visible_by_name, (c_item_t *, const char *, bool));
P3_IF(int, skmod_get_bone_index, (c_item_t *, const char *));
P3_IF(bool, skmod_get_bone_transform, (c_item_t *, int, matrix_t *));
P3_IF(void, skmod_set_shader_by_name, (c_item_t *, const char *, int));
P3_IF(void, skmod_set_shader_by_part_name, (c_item_t *, const char *, const char *));
P3_IF(void, skmod_set_color, (c_item_t *, int, unsigned long));
P3_IF(void, skmod_set_model_draw_time, (c_item_t *, int, float));
P3_IF(void, skmod_set_model_enabled, (c_item_t *, bool));
P3_IF(void, skmod_set_light_limit, (c_item_t *, unsigned int));
P3_IF(bool, skmod_attach_model, (c_item_t *, const char *, c_item_t *, const char *));
P3_IF(bool, skmod_detach_model, (c_item_t *));
P3_IF(bool, skmod_overlay_model, (c_item_t *, c_item_t *));
P3_IF(bool, skmod_unoverlay_model, (c_item_t *));
P3_IF(bool, skmod_calc_dimensions, (c_item_t *, vec3_t *, vec3_t *));
P3_IF(void, skmod_flush_models, ());
P3_IF(void, skmod_set_model_position, (c_item_t *, const vec3_t &));
P3_IF(void, skmod_set_model_bucket, (c_item_t *, int));
P3_IF(bool, skmod_ray_collide, (c_item_t *, const vec3_t &, const vec3_t &, vec3_t *, vec3_t *));

P3_IF(ui_window_e *, ui_wget, (const char *, const char *, bool));
P3_IF(void, ui_wshow, (ui_window_e *, bool));
P3_IF(void, ui_whide, (ui_window_e *));
P3_IF(ui_window_e *, ui_pget, (int));
P3_IF(void, pml_set_bounds, (const rect_t *));
P3_IF(void, pml_set_ref, (float, float));
P3_IF(void, pml_reset, ());
P3_IF(void, pml_get_bounds, (const char *, rect_t *));
P3_IF(void, pml_render, (const char *));
P3_IF(void, pml_buffer_get, (pml_buffer_t *));
P3_IF(void, pml_buffer_flush, (pml_buffer_t *, float, float));
P3_IF(int, message_history_count, ());
P3_IF(entity_proc_t *, spawn_game_world_alloc, (const char *));
P3_IF(void, spawn_game_world_free, (entity_proc_t *));
P3_IF(void, spawn_draw_server, (entity_proc_t *, const vec3_t &));
P3_IF(int, ui_phigh, ());
P3_IF(void, ui_pshow, (int));
P3_IF(void, ui_phide, (int));
P3_IF(void, ui_wfocus, (ui_window_e *));
P3_IF(ui_ctrl_proc_t, ui_get_ctrlcallback, ());
P3_IF(void, pml_scissor, (const rect_t *));
P3_IF(void, pml_scissor_pop, ());

#endif
