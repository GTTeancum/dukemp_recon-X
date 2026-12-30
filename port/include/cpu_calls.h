// The original asks the processor at the start what it is and sets 40 pointers to routines for it (p3d_init_cpu_trampoline). The port always takes the routines in C++, so
// a call through such a pointer can go to them at once, and the small ones need no call at all. Only calls are changed; the pointers stay and point to the same routines.
// Read at the end of p3_math.h.
#ifndef CPU_CALLS_H
#define CPU_CALLS_H

inline float cpu_quotient(float a, float b) { return a / b; }
#define sqrt_acc(a) __builtin_sqrtf(a)
#define sqrt_rgh(a) __builtin_sqrtf(a)
#define div_acc(a, b) cpu_quotient(a, b)
#define div_rgh(a, b) cpu_quotient(a, b)
#define recip_acc(a) cpu_quotient(1.0f, a)
#define recip_rgh(a) cpu_quotient(1.0f, a)

// The bodies of default_vec3_mag and so on in src/p3shared, vector_def.cpp and matrix.cpp
inline float cpu_length(const vec3_t &v) { return __builtin_sqrtf(vec3_dot(v, v)); }
inline void cpu_cross(vec3_t *r, const vec3_t &a, const vec3_t &b)
{
	(*r)[0] = a[2] * b[1] - a[1] * b[2];
	(*r)[1] = a[0] * b[2] - a[2] * b[0];
	(*r)[2] = a[1] * b[0] - a[0] * b[1];
}
inline void cpu_normalize(vec3_t *r, const vec3_t &v)
{
	float l = cpu_length(v);
	if (l != 0.0f) {
		l = 1.0f / l;
		(*r)[0] = v[0] * l;
		(*r)[1] = v[1] * l;
		(*r)[2] = v[2] * l;
	}
}
inline void cpu_unit(matrix_t *m)
{
	memset(m, 0, sizeof(matrix_t));
	m->data[0] = m->data[5] = m->data[10] = m->data[15] = 1.0f;
}
inline void cpu_translate(matrix_t *m, const vec3_t &v)
{
	cpu_unit(m);
	m->data[12] = v[0];
	m->data[13] = v[1];
	m->data[14] = v[2];
}
#define vec3_mag(r, v) (void)(*(r) = cpu_length(v))
#define vec3_mag_rgh(r, v) (void)(*(r) = cpu_length(v))
#define vec3_cross(r, a, b) cpu_cross(r, a, b)
#define vec3_normalize_fast(r, v) cpu_normalize(r, v)
#define unit_matrix(m) cpu_unit(m)
#define translate_matrix(m, v) cpu_translate(m, v)

// port/functions/cpu.cpp
void __fastcall cpu_mult_matrix(matrix_t *r, const matrix_t &a, const matrix_t &b);
void __fastcall cpu_mult_points(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size);
void __fastcall cpu_mult_places(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size);
void __fastcall cpu_mult_vectors(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size);
#define mult_matrix_matrix_no(r, a, b) cpu_mult_matrix(r, a, b)
#define mult_matrix_matrix_lo(r, a, b) cpu_mult_matrix(r, a, b)
#define mult_matrix_matrix_ro(r, a, b) cpu_mult_matrix(r, a, b)
#define mult_point_matrix(out, in, m, count, out_size, in_size) cpu_mult_places(out, in, m, count, out_size, in_size)
#define mult_point_matrixf(out, in, m, count, out_size, in_size) cpu_mult_points(out, in, m, count, out_size, in_size)
#define mult_vector_matrix(out, in, m, count, out_size, in_size) cpu_mult_vectors(out, in, m, count, out_size, in_size)
#define mult_vector_matrixf(out, in, m, count, out_size, in_size) cpu_mult_vectors(out, in, m, count, out_size, in_size)
#endif
