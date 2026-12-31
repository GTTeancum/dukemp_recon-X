// Original scalar and accessor-hoisted source, detached CPU timing/parity.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <string.h>
#include "fixture_vectors.h"
extern "C" bool duke_frustum_old(const vec3_t &,float);
extern "C" bool duke_frustum_dp(const vec3_t &,float);
extern "C" bool duke_frustum_old_set(const vec4_t *,unsigned);
extern "C" bool duke_frustum_dp_set(const vec4_t *,unsigned);
extern "C" bool duke_frustum_old_check(const vec4_t *,unsigned);
extern "C" bool duke_frustum_dp_check(const vec4_t *,unsigned);
typedef bool (*scan_fn)(const vec3_t &,float);
typedef bool (*state_fn)(const vec4_t *,unsigned);
static const scan_fn scans[]={duke_frustum_old,duke_frustum_dp};
static const state_fn sets[]={duke_frustum_old_set,duke_frustum_dp_set};
static const state_fn verifies[]={duke_frustum_old_check,duke_frustum_dp_check};
enum{N=512,REPS=128,PROFILES=5};
struct row_t {
    uint32_t profile,points,reps,visible,first,other,last,verified;
    uint32_t calls[4],positives[4],ticks[4][2];
};
struct receipt_t {
    uint32_t magic[4],version,size,seq,status,checks,hold,rows,frequency_lo,frequency_hi,empty;
    row_t row[PROFILES];
};
static_assert(sizeof(row_t)==96&&sizeof(receipt_t)==536,"frustum timing ABI");
extern "C" {alignas(16) volatile receipt_t duke_frustum_native={
    {0x454b5544,0x53555246,0x50445346,0x54504352},1,sizeof(receipt_t)};}
static volatile receipt_t &r=duke_frustum_native;
static vec4_t coeff[7];
static vec3_t position[N];
static float radius[N];
static unsigned char truth[N],saved_pos[sizeof(position)],saved_rad[sizeof(radius)];
static uint32_t rng=0x286fcbd3u;
static bool ck(bool v){if(!v){r.hold=r.checks+1;return false;}++r.checks;return true;}
static uint32_t draw(){rng=rng*1664525u+1013904223u;return rng;}
static float from_bits(uint32_t u){float v;memcpy(&v,&u,4);return v;}
static uint32_t bits(float v){uint32_t u;memcpy(&u,&v,4);return u;}
static float f32(float f){volatile float v=f;return v;}
static unsigned reject(const vec3_t &v,float rad,unsigned n){
    for(unsigned i=0;i<n;++i){
        const vec4_t &p=coeff[i];
        const float x=f32(p[0]*v[0]),y=f32(p[1]*v[1]),z=f32(p[2]*v[2]);
        const float d=f32(f32(f32(x+y)+z)-p[3]);
        if(f32(d+rad)<=0.0f)return i;
    }
    return n;
}
static void setup_coeff(unsigned p){
    coeff[0].set(1,0,0,-100);coeff[1].set(-1,0,0,-100);
    coeff[2].set(0,1,0,-100);coeff[3].set(0,-1,0,-100);
    coeff[4].set(0,0,1,-100);coeff[5].set(0,0,-1,-100);
    coeff[6].set(0,0,0,-1); // genuine unused seventh storage element
    if(p==4){
        coeff[0].set(1,.125f,-.25f,-90);coeff[1].set(-.75f,.25f,.125f,-90);
        coeff[2].set(.125f,1,.25f,-90);coeff[3].set(-.125f,-1,.125f,-90);
        coeff[4].set(.25f,.125f,1,-90);coeff[5].set(-.25f,.125f,-1,-90);
    }
}
static float coordinate(unsigned bound){
    return (float)((int)(draw()%(2u*bound+1u))-(int)bound)*.25f;
}
static void make_inputs(unsigned p,volatile row_t &z){
    setup_coeff(p);
    const unsigned bound=p==4?512u:240u;
    for(unsigned i=0;i<N;++i){
        float x=coordinate(bound),y=coordinate(bound),zz=coordinate(bound);
        float rad=(float)(draw()%33u)*.25f;
        if(p==1)x=-120.f;
        if(p==2)zz=120.f;
        if(p==3){
            if(!(i%8u))rad=(i&8u)?-0.f:0.f;
            const float edge=(i&1u)?100.f+rad:-100.f-rad;
            const float adjacent=from_bits(bits(edge)+(int)(i%5u)-2);
            if(i&1u)zz=adjacent;else x=adjacent;
        }
        position[i].set(x,y,zz);radius[i]=rad;
        const unsigned rejected=reject(position[i],rad,6);
        truth[i]=(rejected==6);
        if(rejected==6)++z.visible;else if(!rejected)++z.first;
        else if(rejected==5)++z.last;else ++z.other;
    }
    memcpy(saved_pos,position,sizeof(position));memcpy(saved_rad,radius,sizeof(radius));
}
static bool empty_test(){
    setup_coeff(0);
    if(!ck(sets[0](coeff,0)&&sets[1](coeff,0)))return false;
    for(unsigned i=0;i<16;++i){
        const vec3_t p((float)i,+0.f,-0.f);
        if(!ck(scans[0](p,0.f))||!ck(scans[1](p,0.f)))return false;
        r.empty+=2;
    }
    return ck(verifies[0](coeff,0)&&verifies[1](coeff,0));
}
static bool one(unsigned p,volatile row_t &z){
    z.profile=p;z.points=N;z.reps=REPS;make_inputs(p,z);
    if(!ck(sets[0](coeff,6)&&sets[1](coeff,6)))return false;
    static const uint32_t expected[PROFILES][4]={
        {512,0,0,0},{0,512,0,0},{0,0,0,512},{206,153,0,153},{208,75,175,54}};
    if(!ck(z.visible==expected[p][0]&&z.first==expected[p][1]&&
           z.other==expected[p][2]&&z.last==expected[p][3]))return false;
    if(!ck(verifies[0](coeff,6)&&verifies[1](coeff,6)))return false;
    for(unsigned i=0;i<N;++i){
        if(!ck(scans[0](position[i],radius[i])==!!truth[i])||
           !ck(scans[1](position[i],radius[i])==!!truth[i]))return false;
        z.verified+=2;
    }
    const unsigned order[]={0,1,1,0};
    for(unsigned a=0;a<4;++a){
        const unsigned k=order[a];const scan_fn fn=scans[k];uint32_t visible=0;
        const uint64_t start=KeQueryPerformanceCounter();
        for(unsigned j=0;j<REPS;++j){
            for(unsigned i=0;i<N;++i)visible+=(uint32_t)fn(position[i],radius[i]);
            __asm__ volatile("":::"memory");
        }
        const uint64_t stop=KeQueryPerformanceCounter();
        if(!ck(stop>start)||!ck(visible==z.visible*REPS))return false;
        z.calls[a]=N*REPS;z.positives[a]=visible;
        const uint64_t ticks=stop-start;z.ticks[a][0]=(uint32_t)ticks;z.ticks[a][1]=(uint32_t)(ticks>>32);
        for(unsigned i=0;i<N;++i){
            if(!ck(fn(position[i],radius[i])==!!truth[i]))return false;
            ++z.verified;
        }
        if(!ck(verifies[k](coeff,6)&&!memcmp(position,saved_pos,sizeof(position))&&
               !memcmp(radius,saved_rad,sizeof(radius))))return false;
    }
    if(!ck(z.verified==6*N))return false;
    ++r.rows;return true;
}
int main(){
    r.status=3;const uint64_t f=KeQueryPerformanceFrequency();
    r.frequency_lo=(uint32_t)f;r.frequency_hi=(uint32_t)(f>>32);
    bool ok=ck(f!=0)&&empty_test();
    for(unsigned p=0;p<PROFILES&&ok;++p)ok=one(p,r.row[p]);
    if(ok)ok=ck(r.rows==PROFILES&&r.empty==32);
    r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
