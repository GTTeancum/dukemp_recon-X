// The default box contains only six immutable axis normals.  Actual
// object dimensions and contact offsets remain per-object query inputs.
struct xbox_default_collision_box_t {
    cdata_t data;
    vec4_t storage[6];
};
typedef char xbox_default_collision_layout[
    sizeof(void*)==4 && sizeof(cdata_t)==8 && sizeof(vec4_t)==16 &&
    offsetof(xbox_default_collision_box_t,storage)==8 &&
    sizeof(xbox_default_collision_box_t)==104 ? 1 : -1];
static const xbox_default_collision_box_t xbox_default_collision_box = {
    {NULL,6,0},
    {vec4_t(0.0f,1.0f,0.0f,0.0f),vec4_t(0.0f,-1.0f,0.0f,0.0f),
     vec4_t(1.0f,0.0f,0.0f,0.0f),vec4_t(-1.0f,0.0f,0.0f,0.0f),
     vec4_t(0.0f,0.0f,1.0f,0.0f),vec4_t(0.0f,0.0f,-1.0f,0.0f)}
};
static cdata_t *xbox_default_collision_data()
{
    // Original query signatures are non-const; their audited implementations
    // only read this template and write separate result storage.
    return const_cast<cdata_t *>(&xbox_default_collision_box.data);
}
