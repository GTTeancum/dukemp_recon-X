// unit: src/p3shared/cpu_init.cpp
// replaces: void p3d_init_cpu_trampoline(unsigned int flags, bool warn, bool force_default)
// Port: always the C++ versions of the game (its option -nocpu). The seven assembler files of src/p3shared/simd are not part of the port.
// The size of the library's function has 64 bits. memmove: memory_manager::defragment moves blocks by less than their size, which Microsoft's memcpy allows.
// Those for matrices do the same sums in the same order, four at a time.
#include "vectors.h"
struct rows_t {
	float4 row[4];
	rows_t(const matrix_t &m) { memcpy(row, m.data, sizeof(row)); }
};

// The sum of a place in the order of the original's SSE code: (x + y) + (z + the offset)
static inline float4 point4(const float4 *row, const float *v) { return (row[0] * v[0] + row[1] * v[1]) + (row[2] * v[2] + row[3]); }

template<bool point> static inline void mult_all(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size)
{
	rows_t r(*m);
	for (; count; count--) {
		put3(&(*out)[0], point ? point4(r.row, &(*in)[0]) : turn3(r.row, &(*in)[0]));
		out = (vec3_t *)((char *)out + out_size);
		in = (const vec3_t *)((const char *)in + in_size);
	}
}

void __fastcall cpu_mult_matrix(matrix_t *r, const matrix_t &a, const matrix_t &b)
{
	rows_t x(a), y(b);
	for (int i = 0; i < 4; i++)
		x.row[i] = turn3(y.row, (float *)&x.row[i]) + y.row[3] * x.row[i][3];
	memcpy(r->data, x.row, sizeof(x.row));
}

void __fastcall cpu_mult_points(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size) { mult_all<true>(out, in, m, count, out_size, in_size); }

// Divided by w. Of w = 1, which is what the game has, mult_point_matrix_sse makes 1 - 2^-24: rcpss gives 1 - 2^-12, and one step of Newton leaves that. So every place that
// a matrix gives in the original is that much closer to the middle of the world, and a rocket misses the edge that it would meet at the exact place.
void __fastcall cpu_mult_places(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size)
{
	rows_t r(*m);
	for (; count; count--) {
		float4 sum = point4(r.row, &(*in)[0]);
		put3(&(*out)[0], sum * (sum[3] == 1.0f ? 0x1.fffffep-1f : 1.0f / sum[3]));
		out = (vec3_t *)((char *)out + out_size);
		in = (const vec3_t *)((const char *)in + in_size);
	}
}

void __fastcall cpu_mult_vectors(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size) { mult_all<false>(out, in, m, count, out_size, in_size); }

// The last column of both is 0, 0, 0, 1
static void __fastcall mult_sparse_matrix(matrix_t *r, const matrix_t &a, const matrix_t &b)
{
	rows_t x(a), y(b);
	for (int i = 0; i < 4; i++) {
		x.row[i] = turn3(y.row, (float *)&x.row[i]);
		if (i == 3)
			x.row[i] += y.row[3];
		x.row[i][3] = i == 3 ? 1.0f : 0.0f;
	}
	memcpy(r->data, x.row, sizeof(x.row));
}

// default_rotate_matrix asks ten times for the sine and cosine of three angles, of which most are 0.
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_YAW_MATRIX) && DUKEMP_XBOX_YAW_MATRIX
static inline uint32_t yaw_matrix_bits(const float &v)
{
    uint32_t u; __builtin_memcpy(&u,&v,4); return u;
}
static inline bool yaw_matrix_normal_or_zero(uint32_t u)
{
    u &= 0x7fffffffu;
    return u == 0 || (u >= 0x00800000u && u < 0x7f800000u);
}
static inline bool yaw_matrix_exact(matrix_t *m,const vec3_t &v,const float *s,const float *c)
{
    // Only original pure yaw, after the unchanged original trig calls.
    // All retained products by 0/1 and sums with zero are exact for
    // finite normal or zero coefficients. Nearest rounding makes the
    // resulting structural zeros positive in both sparse products.
    if ((yaw_matrix_bits(v[0])|yaw_matrix_bits(v[2])|
         yaw_matrix_bits(s[0])|yaw_matrix_bits(s[2])) & 0x7fffffffu ||
        yaw_matrix_bits(c[0]) != 0x3f800000u ||
        yaw_matrix_bits(c[2]) != 0x3f800000u)
        return false;
    uint32_t sy=yaw_matrix_bits(s[1]),cy=yaw_matrix_bits(c[1]);
    if (!yaw_matrix_normal_or_zero(sy) || !yaw_matrix_normal_or_zero(cy))
        return false;
    uint32_t mxcsr;
    __asm__ volatile("stmxcsr %0":"=m"(mxcsr)::"memory");
    if (mxcsr & 0x6000u) return false;
    uint32_t ny=sy^0x80000000u;
    if (!(sy&0x7fffffffu)) sy=ny=0;
    if (!(cy&0x7fffffffu)) cy=0;
    unit_matrix(m);
    __builtin_memcpy(&m->data[0],&cy,4);
    __builtin_memcpy(&m->data[10],&cy,4);
    __builtin_memcpy(&m->data[2],&sy,4);
    __builtin_memcpy(&m->data[8],&ny,4);
    return true;
}
#endif

static void __fastcall rotate_all(matrix_t *m, const vec3_t &v)
{
#if !defined(DUKEMP_XBOX) || !defined(DUKEMP_XBOX_YAW_MATRIX) || !DUKEMP_XBOX_YAW_MATRIX
	matrix_t x, y, z, t;
#endif
	float s[3], c[3];
	for (int k = 0; k < 3; k++) {
		s[k] = v[k] == 0.0f ? v[k] : t_sin_d(v[k]);
		c[k] = v[k] == 0.0f ? 1.0f : t_cos_d(v[k]);
	}
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_YAW_MATRIX) && DUKEMP_XBOX_YAW_MATRIX
	if (yaw_matrix_exact(m, v, s, c)) return;
	matrix_t x, y, z, t;
#endif
	unit_matrix(&x);
	unit_matrix(&y);
	unit_matrix(&z);
	x.data[5] = x.data[10] = c[0];
	x.data[6] = -s[0];
	x.data[9] = s[0];
	y.data[0] = y.data[10] = c[1];
	y.data[2] = s[1];
	y.data[8] = -s[1];
	z.data[0] = z.data[5] = c[2];
	z.data[1] = -s[2];
	z.data[4] = s[2];
	mult_sparse_matrix(&t, x, y);
	mult_sparse_matrix(m, z, t);
}

#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_CPU_COPY_BLOCKS) && DUKEMP_XBOX_CPU_COPY_BLOCKS
// Snapshot each bounded block before writing; the caller's two valid ranges
// may overlap, and no alignment greater than a byte is required.
template<unsigned N> static inline void cpu_copy_block(unsigned char *d,const unsigned char *s)
{
    unsigned char bytes[N];
    __builtin_memcpy(bytes,s,N);
    __builtin_memcpy(d,bytes,N);
}
static void *cpu_memcpy(void *d, const void *s, unsigned int size)
{
    if(!size||d==s)return d;
    unsigned char *to=(unsigned char *)d;
    const unsigned char *from=(const unsigned char *)s;
    const uintptr_t dst=(uintptr_t)to,src=(uintptr_t)from;
    // No end-address addition in the decision. Only a higher overlapping
    // destination needs the backward order; disjoint ranges can go forward.
    if(dst>src&&dst-src<size) {
        to+=size;from+=size;
        while(size>=16) {
            to-=16;from-=16;cpu_copy_block<16>(to,from);size-=16;
        }
        while(size>=4) {
            to-=4;from-=4;cpu_copy_block<4>(to,from);size-=4;
        }
        while(size){*--to=*--from;--size;}
    } else {
        while(size>=16) {
            cpu_copy_block<16>(to,from);to+=16;from+=16;size-=16;
        }
        while(size>=4) {
            cpu_copy_block<4>(to,from);to+=4;from+=4;size-=4;
        }
        while(size){*to++=*from++;--size;}
    }
    return d;
}
#else
static void *cpu_memcpy(void *d, const void *s, unsigned int size) { return memmove(d, s, size); }
#endif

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
	rotate_matrix = rotate_all;
	mult_point_matrix = cpu_mult_places;
	mult_point_matrixf = cpu_mult_points;
	mult_point_matrix_z = default_mult_point_matrix_z;
	mult_vector_matrix = cpu_mult_vectors;
	mult_vector_matrixf = cpu_mult_vectors;
	mult_matrix_matrix_lo = cpu_mult_matrix;
	mult_matrix_matrix_ro = cpu_mult_matrix;
	mult_matrix_matrix_no = cpu_mult_matrix;
	mult_sparse_matrix_matrix_no = mult_sparse_matrix;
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
	message("<cpu> Code base forced to default C++ versions.");
}
