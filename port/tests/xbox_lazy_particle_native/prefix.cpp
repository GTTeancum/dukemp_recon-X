#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#if defined(NXDK)
#include <windows.h>
#endif
#define DUKEMP_XBOX 1
#define PORT_CUT(...) __extension__({ _Pragma("clang fp eval_method(double)") (int)(__VA_ARGS__); })
#define RAD2DEG(a) ((a)*57.2957795130823)
typedef long long port_int64;
static unsigned checks,allocs,frees,live_bytes,peak_bytes,scale_calls,draws,draw_nodes,shader_releases,sound_releases,arm;
static unsigned initial_allocs,initial_bytes;
struct row_t {uint32_t initial_allocs,initial_bytes,allocs,frees,peak_bytes,live_bytes,scale_calls,draws,draw_nodes,shader_releases,sound_releases,checks;};
struct fixture_receipt_t {uint32_t magic[4],version,size,seq,status,checks,hold,arms,pointers,particle_bytes,debris_bytes;row_t rows[2];};
typedef char receipt_width[sizeof(fixture_receipt_t)==152?1:-1];
extern "C" { __attribute__((aligned(16))) volatile fixture_receipt_t duke_xbox_lazy_particle_fixture={
    {0x454b5544,0x54524150,0x595a414c,0x54504352},1,sizeof(fixture_receipt_t)}; }
static void __attribute__((noreturn)) finish(unsigned status,unsigned hold) {
    duke_xbox_lazy_particle_fixture.checks=checks;duke_xbox_lazy_particle_fixture.hold=hold;
    duke_xbox_lazy_particle_fixture.status=status;
    __atomic_store_n(&duke_xbox_lazy_particle_fixture.seq,2u,__ATOMIC_RELEASE);
#if defined(NXDK)
    for(;;)Sleep(1000);
#else
    printf("status %u checks %u hold %u\n",status,checks,hold);exit(status==1?0:1);
#endif
}
static void check(bool ok){++checks;if(!ok)finish(2,checks);}
struct vec2_t {float x,y;void set(float a,float b){x=a;y=b;}};
struct vec3_t {
    float p[3];
    vec3_t(){} vec3_t(float x,float y,float z){set(x,y,z);}
    void set(float x,float y,float z){p[0]=x;p[1]=y;p[2]=z;}
    float &operator[](unsigned i){return p[i];} const float &operator[](unsigned i) const{return p[i];}
    vec3_t operator+(const vec3_t &v)const{return vec3_t(p[0]+v[0],p[1]+v[1],p[2]+v[2]);}
    vec3_t operator-(const vec3_t &v)const{return vec3_t(p[0]-v[0],p[1]-v[1],p[2]-v[2]);}
    vec3_t operator*(float s)const{return vec3_t(p[0]*s,p[1]*s,p[2]*s);}
    void operator+=(const vec3_t &v){*this=*this+v;}
    void operator*=(float s){*this=*this*s;}
    float length_squared()const{return p[0]*p[0]+p[1]*p[1]+p[2]*p[2];}
};
static bool xyz(const vec3_t &v,float x,float y,float z){return v[0]==x&&v[1]==y&&v[2]==z;}
struct sprite_t {vec3_t pos;unsigned long color;float size,rotation;vec2_t uv0,uv1;sprite_t *next_sprite;};
struct c_item_t {int id;};static c_item_t test_shader={7};
struct psys_mesh_t;
struct model_stub {void stop(){check(false);} template<class T>void update(T *){check(false);}};
struct entity_proc_t {double loc_tdelta,loc_time;};
struct owner_t {void *p;size_t n;};static owner_t owners[32];
static void *mem_sys_alloc(size_t n) {
    check(n>0&&n<=148u*500u);void *p=malloc(n);check(p!=0);
    unsigned i=0;while(i<32&&owners[i].p)++i;check(i<32);
    owners[i].p=p;owners[i].n=n;
    // Distinct initialization proves the existing generated zero-fill remains.
    memset(p,0xa5,n);++allocs;live_bytes+=(unsigned)n;
    if(live_bytes>peak_bytes)peak_bytes=live_bytes;return p;
}
static void mem_sys_free(void *p) {
    if(!p)return;unsigned i=0;while(i<32&&owners[i].p!=p)++i;check(i<32);
    live_bytes-=(unsigned)owners[i].n;owners[i].p=0;owners[i].n=0;
    ++frees;free(p);
}
static void error(const char *,...){check(false);}
struct scale_t {float scale;float get_effects_scale(){++scale_calls;return scale;}};
static scale_t gm;static scale_t *game_module=&gm;
static void ci_dec_refs(c_item_t *p){check(p==&test_shader);++shader_releases;}
static void skmod_free(c_item_t *){check(false);}
struct sounds_t {void release(){++sound_releases;}};
static const void *rend_camera_matrix(){return &test_shader;}
static void mult_vector_matrixf(vec3_t *out,const vec3_t *src,const void *,int,size_t,size_t){*out=*src;check(false);}
static void mult_point_matrix_z(float *out,const vec3_t *src,const void *m,int n,size_t a,size_t b){
    check(m==&test_shader&&n==1&&a==sizeof(vec3_t)&&b==sizeof(vec3_t));*out=(*src)[2];
}
static sprite_t *draw_expected[8];static unsigned draw_expected_n;
static void rend_sprite(c_item_t *shader,const vec3_t &,float alpha,int n,sprite_t *p,float w,float h,bool linked,float depth) {
    check(shader==&test_shader&&alpha==255.0f&&w==0.2f&&h==0.2f&&linked&&depth==-1.0f);
    check(n==(int)draw_expected_n&&n>0&&n<=8);++draws;
    for(int i=0;i<n;++i){check(p==draw_expected[i]);++draw_nodes;if(i+1<n)p=p->next_sprite;}
}
