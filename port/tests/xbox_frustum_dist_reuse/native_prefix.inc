#include "fixture_vectors.h"
#include <string.h>
static bool dirty;
static unsigned num_planes,refreshes;
static vec4_t planes[7],pending[7];
static float marker[1][4];
static const float (*port_frustum)[4];
static void update_frustum(){
    ++refreshes;
    for(unsigned i=0;i<7;++i)planes[i]=pending[i];
    num_planes=6;dirty=false;
}
#define P3_EXPORT extern "C"
extern "C" uchar_or_bool DUKEMP_DIST_SPHERE(const vec3_t &,float);
#define rend_sphere_visible DUKEMP_DIST_SPHERE
#define rend_sphere_visible_dist DUKEMP_DIST_RUN
