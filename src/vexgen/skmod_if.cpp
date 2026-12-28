// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_skmod.h"

extern "C" { bool (*skmod_base_transform)(const matrix_t *); }
extern "C" { c_item_t * (*skmod_alloc)(const char *, const char **, int); }
extern "C" { void (*skmod_flush_models)(); }
extern "C" { void (*skmod_draw)(c_item_t *); }
extern "C" { void (*skmod_set_color)(c_item_t *, int, unsigned long); }
extern "C" { void (*skmod_get_color)(); }
extern "C" { unsigned int (*skmod_copy_mesh)(c_item_t *, int, void *, unsigned int); }
extern "C" { bool (*skmod_ray_collide)(c_item_t *, const vec3_t &, const vec3_t &, vec3_t *, vec3_t *); }
extern "C" { void (*skmod_free)(c_item_t *); }
extern "C" { void (*skmod_set_model_enabled)(c_item_t *, bool); }
extern "C" { void (*skmod_set_model_position)(c_item_t *, const vec3_t &); }
extern "C" { void (*skmod_set_model_bucket)(c_item_t *, int); }
extern "C" { void (*skmod_set_model_draw_time)(c_item_t *, int, float); }
extern "C" { bool (*skmod_calc_dimensions)(c_item_t *, vec3_t *, vec3_t *); }
extern "C" { skmod_anim_t * (*skmod_load_animation)(const char *); }
extern "C" { bool (*skmod_unload_animation)(skmod_anim_t *); }
extern "C" { void (*skmod_play_animation)(); }
extern "C" { skmod_control_t (*skmod_add_animation)(c_item_t *, skmod_anim_t *); }
extern "C" { void (*skmod_release_anim)(c_item_t *, skmod_control_t); }
extern "C" { void (*skmod_set_anim_parm)(c_item_t *, skmod_control_t, int, double); }
extern "C" { double (*skmod_get_anim_parm)(c_item_t *, skmod_control_t, int); }
extern "C" { void (*skmod_anim_priority)(c_item_t *, skmod_control_t, double); }
extern "C" { void (*skmod_remove_anim)(c_item_t *, skmod_control_t); }
extern "C" { bool (*skmod_anim_finished)(c_item_t *, skmod_control_t); }
extern "C" { skmod_pose_t (*skmod_open_pose)(int); }
extern "C" { void (*skmod_close_pose)(skmod_pose_t); }
extern "C" { void (*skmod_set_pose_bone_name)(skmod_pose_t, int, const char *); }
extern "C" { void (*skmod_set_pose_relative)(); }
extern "C" { void (*skmod_copy_pose_bones)(skmod_pose_t, c_item_t *); }
extern "C" { void (*skmod_set_pose_position)(); }
extern "C" { void (*skmod_set_pose_rotation)(skmod_pose_t, int, const vec3_t &, int); }
extern "C" { skmod_control_t (*skmod_add_pose_animation)(c_item_t *, skmod_pose_t, double); }
extern "C" { void (*skmod_rmv_pose_animation)(c_item_t *, skmod_control_t); }
extern "C" { int (*skmod_get_bone_index)(c_item_t *, const char *); }
extern "C" { bool (*skmod_get_bone_transform)(c_item_t *, int, matrix_t *); }
extern "C" { void (*skmod_get_bone_name)(); }
extern "C" { void (*skmod_get_bone_count)(); }
extern "C" { int (*skmod_get_part_count)(c_item_t *); }
extern "C" { const char * (*skmod_get_part_name)(c_item_t *, int); }
extern "C" { int (*skmod_get_part_index)(c_item_t *, const char *); }
extern "C" { void (*skmod_set_part_visible)(c_item_t *, int, bool); }
extern "C" { bool (*skmod_get_part_visible)(c_item_t *, int); }
extern "C" { void (*skmod_set_part_visible_by_name)(c_item_t *, const char *, bool); }
extern "C" { bool (*skmod_get_part_visible_by_name)(c_item_t *, const char *); }
extern "C" { bool (*skmod_attach_model)(c_item_t *, const char *, c_item_t *, const char *); }
extern "C" { bool (*skmod_detach_model)(c_item_t *); }
extern "C" { bool (*skmod_overlay_model)(c_item_t *, c_item_t *); }
extern "C" { bool (*skmod_unoverlay_model)(c_item_t *); }
extern "C" { void (*skmod_set_shader_by_name)(c_item_t *, const char *, int); }
extern "C" { void (*skmod_set_shader_by_part_name)(c_item_t *, const char *, const char *); }
extern "C" { void (*skmod_set_shader)(); }
extern "C" { void (*skmod_update_time)(double); }
extern "C" { double (*skmod_get_time)(); }
extern "C" { void (*skmod_set_light_limit)(c_item_t *, unsigned int); }

void skmod_if_init(void *handle)
{
	skmod_base_transform = (bool (*)(const matrix_t *))GetProcAddress((HMODULE)handle, "skmod_base_transform");
	skmod_alloc = (c_item_t * (*)(const char *, const char **, int))GetProcAddress((HMODULE)handle, "skmod_alloc");
	skmod_flush_models = (void (*)())GetProcAddress((HMODULE)handle, "skmod_flush_models");
	skmod_draw = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "skmod_draw");
	skmod_set_color = (void (*)(c_item_t *, int, unsigned long))GetProcAddress((HMODULE)handle, "skmod_set_color");
	skmod_get_color = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_color");
	skmod_copy_mesh = (unsigned int (*)(c_item_t *, int, void *, unsigned int))GetProcAddress((HMODULE)handle, "skmod_copy_mesh");
	skmod_ray_collide = (bool (*)(c_item_t *, const vec3_t &, const vec3_t &, vec3_t *, vec3_t *))GetProcAddress((HMODULE)handle, "skmod_ray_collide");
	skmod_free = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "skmod_free");
	skmod_set_model_enabled = (void (*)(c_item_t *, bool))GetProcAddress((HMODULE)handle, "skmod_set_model_enabled");
	skmod_set_model_position = (void (*)(c_item_t *, const vec3_t &))GetProcAddress((HMODULE)handle, "skmod_set_model_position");
	skmod_set_model_bucket = (void (*)(c_item_t *, int))GetProcAddress((HMODULE)handle, "skmod_set_model_bucket");
	skmod_set_model_draw_time = (void (*)(c_item_t *, int, float))GetProcAddress((HMODULE)handle, "skmod_set_model_draw_time");
	skmod_calc_dimensions = (bool (*)(c_item_t *, vec3_t *, vec3_t *))GetProcAddress((HMODULE)handle, "skmod_calc_dimensions");
	skmod_load_animation = (skmod_anim_t * (*)(const char *))GetProcAddress((HMODULE)handle, "skmod_load_animation");
	skmod_unload_animation = (bool (*)(skmod_anim_t *))GetProcAddress((HMODULE)handle, "skmod_unload_animation");
	skmod_play_animation = (void (*)())GetProcAddress((HMODULE)handle, "skmod_play_animation");
	skmod_add_animation = (skmod_control_t (*)(c_item_t *, skmod_anim_t *))GetProcAddress((HMODULE)handle, "skmod_add_animation");
	skmod_release_anim = (void (*)(c_item_t *, skmod_control_t))GetProcAddress((HMODULE)handle, "skmod_release_anim");
	skmod_set_anim_parm = (void (*)(c_item_t *, skmod_control_t, int, double))GetProcAddress((HMODULE)handle, "skmod_set_anim_parm");
	skmod_get_anim_parm = (double (*)(c_item_t *, skmod_control_t, int))GetProcAddress((HMODULE)handle, "skmod_get_anim_parm");
	skmod_anim_priority = (void (*)(c_item_t *, skmod_control_t, double))GetProcAddress((HMODULE)handle, "skmod_anim_priority");
	skmod_remove_anim = (void (*)(c_item_t *, skmod_control_t))GetProcAddress((HMODULE)handle, "skmod_remove_anim");
	skmod_anim_finished = (bool (*)(c_item_t *, skmod_control_t))GetProcAddress((HMODULE)handle, "skmod_anim_finished");
	skmod_open_pose = (skmod_pose_t (*)(int))GetProcAddress((HMODULE)handle, "skmod_open_pose");
	skmod_close_pose = (void (*)(skmod_pose_t))GetProcAddress((HMODULE)handle, "skmod_close_pose");
	skmod_set_pose_bone_name = (void (*)(skmod_pose_t, int, const char *))GetProcAddress((HMODULE)handle, "skmod_set_pose_bone_name");
	skmod_set_pose_relative = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_pose_relative");
	skmod_copy_pose_bones = (void (*)(skmod_pose_t, c_item_t *))GetProcAddress((HMODULE)handle, "skmod_copy_pose_bones");
	skmod_set_pose_position = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_pose_position");
	skmod_set_pose_rotation = (void (*)(skmod_pose_t, int, const vec3_t &, int))GetProcAddress((HMODULE)handle, "skmod_set_pose_rotation");
	skmod_add_pose_animation = (skmod_control_t (*)(c_item_t *, skmod_pose_t, double))GetProcAddress((HMODULE)handle, "skmod_add_pose_animation");
	skmod_rmv_pose_animation = (void (*)(c_item_t *, skmod_control_t))GetProcAddress((HMODULE)handle, "skmod_rmv_pose_animation");
	skmod_get_bone_index = (int (*)(c_item_t *, const char *))GetProcAddress((HMODULE)handle, "skmod_get_bone_index");
	skmod_get_bone_transform = (bool (*)(c_item_t *, int, matrix_t *))GetProcAddress((HMODULE)handle, "skmod_get_bone_transform");
	skmod_get_bone_name = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_bone_name");
	skmod_get_bone_count = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_bone_count");
	skmod_get_part_count = (int (*)(c_item_t *))GetProcAddress((HMODULE)handle, "skmod_get_part_count");
	skmod_get_part_name = (const char * (*)(c_item_t *, int))GetProcAddress((HMODULE)handle, "skmod_get_part_name");
	skmod_get_part_index = (int (*)(c_item_t *, const char *))GetProcAddress((HMODULE)handle, "skmod_get_part_index");
	skmod_set_part_visible = (void (*)(c_item_t *, int, bool))GetProcAddress((HMODULE)handle, "skmod_set_part_visible");
	skmod_get_part_visible = (bool (*)(c_item_t *, int))GetProcAddress((HMODULE)handle, "skmod_get_part_visible");
	skmod_set_part_visible_by_name = (void (*)(c_item_t *, const char *, bool))GetProcAddress((HMODULE)handle, "skmod_set_part_visible_by_name");
	skmod_get_part_visible_by_name = (bool (*)(c_item_t *, const char *))GetProcAddress((HMODULE)handle, "skmod_get_part_visible_by_name");
	skmod_attach_model = (bool (*)(c_item_t *, const char *, c_item_t *, const char *))GetProcAddress((HMODULE)handle, "skmod_attach_model");
	skmod_detach_model = (bool (*)(c_item_t *))GetProcAddress((HMODULE)handle, "skmod_detach_model");
	skmod_overlay_model = (bool (*)(c_item_t *, c_item_t *))GetProcAddress((HMODULE)handle, "skmod_overlay_model");
	skmod_unoverlay_model = (bool (*)(c_item_t *))GetProcAddress((HMODULE)handle, "skmod_unoverlay_model");
	skmod_set_shader_by_name = (void (*)(c_item_t *, const char *, int))GetProcAddress((HMODULE)handle, "skmod_set_shader_by_name");
	skmod_set_shader_by_part_name = (void (*)(c_item_t *, const char *, const char *))GetProcAddress((HMODULE)handle, "skmod_set_shader_by_part_name");
	skmod_set_shader = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_shader");
	skmod_update_time = (void (*)(double))GetProcAddress((HMODULE)handle, "skmod_update_time");
	skmod_get_time = (double (*)())GetProcAddress((HMODULE)handle, "skmod_get_time");
	skmod_set_light_limit = (void (*)(c_item_t *, unsigned int))GetProcAddress((HMODULE)handle, "skmod_set_light_limit");
}
