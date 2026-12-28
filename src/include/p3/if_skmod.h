#ifndef IF_SKMOD_H
#define IF_SKMOD_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

struct skmod_anim_t;	// loaded animation (skmod.cpp)
typedef unsigned int skmod_control_t;	// animation running on a model instance, 0: none (skmod: the one played last)
typedef int skmod_pose_t;	// pose set by the program, 0: none

P3_IF(bool, skmod_base_transform, (const matrix_t *));
P3_IF(c_item_t *, skmod_alloc, (const char *, const char **, int));
P3_IF(void, skmod_flush_models, ());
P3_IF(void, skmod_draw, (c_item_t *));
P3_IF(void, skmod_set_color, (c_item_t *, int, unsigned long));
P3_IF_UNPROVEN(skmod_get_color);  // at least 2 argument words (callee)
P3_IF(unsigned int, skmod_copy_mesh, (c_item_t *, int, void *, unsigned int));
P3_IF(bool, skmod_ray_collide, (c_item_t *, const vec3_t &, const vec3_t &, vec3_t *, vec3_t *));
P3_IF(void, skmod_free, (c_item_t *));
P3_IF(void, skmod_set_model_enabled, (c_item_t *, bool));
P3_IF(void, skmod_set_model_position, (c_item_t *, const vec3_t &));
P3_IF(void, skmod_set_model_bucket, (c_item_t *, int));
P3_IF(void, skmod_set_model_draw_time, (c_item_t *, int, float));
P3_IF(bool, skmod_calc_dimensions, (c_item_t *, vec3_t *, vec3_t *));
P3_IF(skmod_anim_t *, skmod_load_animation, (const char *));
P3_IF(bool, skmod_unload_animation, (skmod_anim_t *));
P3_IF_UNPROVEN(skmod_play_animation);  // at least 7 argument words (callee)
P3_IF(skmod_control_t, skmod_add_animation, (c_item_t *, skmod_anim_t *));
P3_IF(void, skmod_release_anim, (c_item_t *, skmod_control_t));
P3_IF(void, skmod_set_anim_parm, (c_item_t *, skmod_control_t, int, double));
P3_IF(double, skmod_get_anim_parm, (c_item_t *, skmod_control_t, int));
P3_IF(void, skmod_anim_priority, (c_item_t *, skmod_control_t, double));
P3_IF(void, skmod_remove_anim, (c_item_t *, skmod_control_t));
P3_IF(bool, skmod_anim_finished, (c_item_t *, skmod_control_t));
P3_IF(skmod_pose_t, skmod_open_pose, (int));
P3_IF(void, skmod_close_pose, (skmod_pose_t));
P3_IF(void, skmod_set_pose_bone_name, (skmod_pose_t, int, const char *));
P3_IF_UNPROVEN(skmod_set_pose_relative);  // at least 2 argument words (callee)
P3_IF(void, skmod_copy_pose_bones, (skmod_pose_t, c_item_t *));
P3_IF_UNPROVEN(skmod_set_pose_position);  // at least 4 argument words (callee)
P3_IF(void, skmod_set_pose_rotation, (skmod_pose_t, int, const vec3_t &, int));
P3_IF(skmod_control_t, skmod_add_pose_animation, (c_item_t *, skmod_pose_t, double));
P3_IF(void, skmod_rmv_pose_animation, (c_item_t *, skmod_control_t));
P3_IF(int, skmod_get_bone_index, (c_item_t *, const char *));
P3_IF(bool, skmod_get_bone_transform, (c_item_t *, int, matrix_t *));
P3_IF_UNPROVEN(skmod_get_bone_name);  // at least 4 argument words (callee)
P3_IF_UNPROVEN(skmod_get_bone_count);  // at least 1 argument words (callee)
P3_IF(int, skmod_get_part_count, (c_item_t *));
P3_IF(const char *, skmod_get_part_name, (c_item_t *, int));
P3_IF(int, skmod_get_part_index, (c_item_t *, const char *));
P3_IF(void, skmod_set_part_visible, (c_item_t *, int, bool));
P3_IF(bool, skmod_get_part_visible, (c_item_t *, int));
P3_IF(void, skmod_set_part_visible_by_name, (c_item_t *, const char *, bool));
P3_IF(bool, skmod_get_part_visible_by_name, (c_item_t *, const char *));
P3_IF(bool, skmod_attach_model, (c_item_t *, const char *, c_item_t *, const char *));
P3_IF(bool, skmod_detach_model, (c_item_t *));
P3_IF(bool, skmod_overlay_model, (c_item_t *, c_item_t *));
P3_IF(bool, skmod_unoverlay_model, (c_item_t *));
P3_IF(void, skmod_set_shader_by_name, (c_item_t *, const char *, int));
P3_IF(void, skmod_set_shader_by_part_name, (c_item_t *, const char *, const char *));
P3_IF_UNPROVEN(skmod_set_shader);  // 3 argument words (call sites)
P3_IF(void, skmod_update_time, (double));
P3_IF(double, skmod_get_time, ());
P3_IF(void, skmod_set_light_limit, (c_item_t *, unsigned int));

#endif
