// Detached synthetic state only; no game or matrix creation.
#include "fixture_vectors.h"
#include <string.h>
static bool dirty;
static unsigned num_planes,unexpected_refresh;
static vec4_t planes[7];
static const float (*port_frustum)[4];
static void update_frustum(){++unexpected_refresh;dirty=false;} // forbidden during fixture
extern "C" bool DUKE_FRUSTUM_RUN(const vec3_t &,float);
#define rend_sphere_visible DUKE_FRUSTUM_RUN
#include "rend_projection.cpp"
#undef rend_sphere_visible
extern "C" bool DUKE_FRUSTUM_SET(const vec4_t *p,unsigned n){
    if(!p||(n!=0&&n!=6))return false;
    for(unsigned i=0;i<7;++i)planes[i]=p[i];
    num_planes=n;dirty=false;unexpected_refresh=0;port_frustum=0;
    return true;
}
extern "C" bool DUKE_FRUSTUM_CHECK(const vec4_t *p,unsigned n){
    return p&&!dirty&&!unexpected_refresh&&!port_frustum&&num_planes==n&&
        !memcmp(planes,p,sizeof(planes));
}
