// unit: src/p3shared/cpu_init.cpp
// replaces: void p3d_init_cpu_trampoline(unsigned int flags, bool warn, bool force_default)
// Port: always the C++ versions of the game (its option -nocpu). The seven assembler files of src/p3shared/simd are not part of the port.
// The size of the library's function has 64 bits. memmove: memory_manager::defragment moves blocks by less than their size, which Microsoft's memcpy allows.
#if defined(__ARM_NEON) && !defined(__aarch64__)
#include <arm_neon.h>
// default_mult_point_matrixf and default_mult_vector_matrixf: the same sums in the same order, three at a time
template<bool point> static void neon_mult(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size)
{
	float32x4_t x = vld1q_f32(m->data), y = vld1q_f32(m->data + 4), z = vld1q_f32(m->data + 8), w = vld1q_f32(m->data + 12);
	for (; count; count--) {
		const float *v = (const float *)in;
		float *r = (float *)out;
		float32x2_t xy = vld1_f32(v);
		float32x4_t sum = vmlaq_n_f32(vmlaq_lane_f32(vmulq_lane_f32(x, xy, 0), y, xy, 1), z, v[2]);
		if (point)
			sum = vaddq_f32(sum, w);
		vst1_f32(r, vget_low_f32(sum));
		vst1q_lane_f32(r + 2, sum, 2);
		out = (vec3_t *)((char *)out + out_size);
		in = (const vec3_t *)((const char *)in + in_size);
	}
}
#endif

static void *cpu_memcpy(void *d, const void *s, unsigned int size) { return memmove(d, s, size); }

void p3d_init_cpu_trampoline(unsigned int flags, bool warn, bool force_default)
{
	message("<cpu> Setting up code base to default C++ versions");
	t_sin_r = default_sin_r;
	t_cos_r = default_cos_r;
	t_sincos_r = default_sincos_r;
	t_sin_d = default_sin_d;
	t_cos_d = default_cos_d;
	t_sincos_d = default_sincos_d;
	memset32b = default_memset32b;
	memcpy32b = default_memcpy32b;
	div_acc = default_div_acc;
	div_rgh = default_div_rgh;
	recip_acc = default_recip_acc;
	recip_rgh = default_recip_rgh;
	sqrt_acc = default_sqrt_acc;
	sqrt_rgh = default_sqrt_rgh;
	vec3_mag = default_vec3_mag;
	vec3_mag_rgh = default_vec3_mag_rgh;
	vec3_cross = default_vec3_cross;
	vec3_cmp_mag = default_vec3_cmp_mag;
	vec3_cmp = default_vec3_cmp;
	vec3_normalize_fast = default_vec3_normalize_fast;
	vec3_rotate = default_vec3_rotate;
	unit_matrix = default_unit_matrix;
	translate_matrix = default_translate_matrix;
	scale_matrix = default_scale_matrix;
	rotate_matrix = default_rotate_matrix;
	mult_point_matrix = default_mult_point_matrix;
	mult_point_matrixf = default_mult_point_matrixf;
	mult_point_matrix_z = default_mult_point_matrix_z;
	mult_vector_matrix = default_mult_vector_matrix;
	mult_vector_matrixf = default_mult_vector_matrixf;
	mult_matrix_matrix_lo = default_mult_matrix_matrix_lo;
	mult_matrix_matrix_ro = default_mult_matrix_matrix_ro;
	mult_matrix_matrix_no = default_mult_matrix_matrix_no;
	mult_sparse_matrix_matrix_no = default_mult_sparse_matrix_matrix_no;
	transpose_matrix = default_transpose_matrix;
	matrix_get_inverse = default_matrix_get_inverse;
	map_add_patch = default_map_add_patch;
	map_add_scaled_patch = default_map_add_scaled_patch;
	map_add_map_scaled_patch = default_map_add_map_scaled_patch;
	rgb_stream_add = default_rgb_stream_add;
	rgb_stream_add_noalpha = default_rgb_stream_add_noalpha;
	rgb_stream_scale = default_rgb_stream_scale;
	rgb_stream_scale_const = default_rgb_stream_scale_const;
	rgb_stream_scaled_add = default_rgb_stream_scaled_add;
	rgb_stream_scaled_add_noalpha = default_rgb_stream_scaled_add_noalpha;
	mm_memcpy = cpu_memcpy;
#if defined(__ARM_NEON) && !defined(__aarch64__)
	mult_point_matrixf = neon_mult<true>;
	mult_vector_matrixf = neon_mult<false>;
#endif
	message("<cpu> Code base forced to default C++ versions.");
}
