// unit: src/prism3d/rend_projection.cpp
// replaces: uchar_or_bool rend_sphere_visible(const vec3_t &pos, float radius)
// Port: the same sums, with NEON for four planes at a time: each comparison of a float makes an ARM processor wait.
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif
uchar_or_bool rend_sphere_visible(const vec3_t &pos, float radius)
{
	if (dirty) {
		update_frustum();
		port_frustum = (const float (*)[4])planes;
	}
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_FRUSTUM_DP) && DUKEMP_XBOX_FRUSTUM_DP
    // The original operator[] reads dp()[i]; avoid its repeated out-of-line
    // calls in this constructor-preserving O0 unit, without changing any
    // arithmetic order, plane order, or early exit.
    if(!num_planes)return true;
    const float *xyz=&pos[0];
    const float x=xyz[0],y=xyz[1],z=xyz[2];
    for(unsigned i=0;i<num_planes;++i) {
        const vec4_t &plane=planes[i];
        const float *p=&plane[0];
        if(p[0]*x+p[1]*y+p[2]*z-p[3]+radius<=0.0f)
            return false;
    }
    return true;
#elif defined(__ARM_NEON)
	for (unsigned int i = 0; i < num_planes; i += 4) {
		float32x4x4_t p = vld4q_f32(&planes[i][0]);
		float32x4_t d = vaddq_f32(vmulq_n_f32(p.val[0], pos[0]), vmulq_n_f32(p.val[1], pos[1]));
		d = vaddq_f32(d, vmulq_n_f32(p.val[2], pos[2]));
		d = vaddq_f32(vsubq_f32(d, p.val[3]), vdupq_n_f32(radius));
		uint32x4_t out = vcleq_f32(d, vdupq_n_f32(0.0f));
		uint32x2_t any = vorr_u32(vget_low_u32(out), vget_high_u32(out));
		if (vget_lane_u32(any, 0) | vget_lane_u32(any, 1))
			return false;
	}
	return true;
#else
	vec4_t *p = planes;
	for (int i = 0; i < num_planes; i++) {
		const vec4_t &plane = *p;
		if (plane[0] * pos[0] + plane[1] * pos[1] + plane[2] * pos[2] - plane[3] + radius <= 0.0f)
			return false;
		p++;
	}
	return true;
#endif
}
