#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <errno.h>
#include <string.h>
#include "fixture_vectors.h"
extern "C" uchar_or_bool duke_dist_old(const vec3_t &,float,float);
extern "C" uchar_or_bool duke_dist_new(const vec3_t &,float,float);
extern "C" bool duke_dist_old_set(const vec4_t *,const vec4_t *,unsigned,bool);
extern "C" bool duke_dist_new_set(const vec4_t *,const vec4_t *,unsigned,bool);
extern "C" bool duke_dist_old_check(const vec4_t *,const vec4_t *,unsigned,unsigned);
extern "C" bool duke_dist_new_check(const vec4_t *,const vec4_t *,unsigned,unsigned);
typedef uchar_or_bool (*scan_fn)(const vec3_t &,float,float);
typedef bool (*set_fn)(const vec4_t *,const vec4_t *,unsigned,bool);
typedef bool (*check_fn)(const vec4_t *,const vec4_t *,unsigned,unsigned);
static const scan_fn scans[]={duke_dist_old,duke_dist_new};
static const set_fn sets[]={duke_dist_old_set,duke_dist_new_set};
static const check_fn verifies[]={duke_dist_old_check,duke_dist_new_check};
enum {N=512,REPS=128,PROFILES=5};
struct distance_row_t {
    uint32_t profile,points,reps,distance_reject,sphere_reject,visible,verified;
    uint32_t calls[4],positives[4],ticks[4][2];
};
struct distance_receipt_t {
    uint32_t magic[4],version,size,seq,status,checks,hold,rows,frequency_lo,frequency_hi,boundary;
    distance_row_t row[PROFILES];
};
static_assert(sizeof(distance_row_t)==92&&sizeof(distance_receipt_t)==516,"native ordered distance ABI");
extern "C" {alignas(16) volatile distance_receipt_t duke_dist_native={
    {0x454b5544u,0x54534944u,0x314c4758u,0x54504352u},1,sizeof(distance_receipt_t)
};}
static volatile distance_receipt_t&r=duke_dist_native;
struct fp_t{uint16_t cw,sw;uint32_t mx;};
static fp_t fp(){fp_t f;__asm__ volatile("fnstcw %0\n\tfnstsw %1\n\tstmxcsr %2":"=m"(f.cw),"=m"(f.sw),"=m"(f.mx)::"memory");return f;}
static bool controls(fp_t a,fp_t b){return a.cw==b.cw&&(a.mx&~0x3fu)==(b.mx&~0x3fu)&&(a.sw&0x3800u)==(b.sw&0x3800u);}
static bool sticky(fp_t a,fp_t b){return (a.sw&0x3fu)==(b.sw&0x3fu)&&(a.mx&0x3fu)==(b.mx&0x3fu);}
static bool ck(bool ok){if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;}
static vec4_t coeff[7],future[7];
static vec3_t pos[N];
static float radius[N],distance_limit[N];
static unsigned char truth[N],saved_pos[sizeof(pos)],saved_radius[sizeof(radius)],saved_distance[sizeof(distance_limit)];
static float f32(float v){volatile float f=v;return f;}
static float signed_dot(const vec4_t&p,const vec3_t&v){
    return f32(f32(f32(f32(p[0]*v[0])+f32(p[1]*v[1]))+f32(p[2]*v[2]))-p[3]);
}
static unsigned oracle(const vec4_t*p,unsigned n,const vec3_t&v,float rr,float dd){
    if(f32(signed_dot(p[4],v)-dd)>0.0f)return 0;
    for(unsigned i=0;i<n;++i)if(f32(signed_dot(p[i],v)+rr)<=0.0f)return 1;
    return 2;
}
static bool pair(const vec3_t&v,float rad,float dist,bool want){
    const fp_t a=fp();errno=123;const bool b=scans[0](v,rad,dist);const fp_t old=fp();int be=errno;
    errno=123;const bool c=scans[1](v,rad,dist);const fp_t now=fp();int ce=errno;
    return ck(b==want)&&ck(c==want)&&ck(be==123&&ce==be)&&ck(controls(a,old)&&controls(a,now))&&ck(sticky(old,now));
}
static void neutral(){
    for(unsigned i=0;i<7;++i){coeff[i].set(0,0,0,-1);future[i].set(0,0,0,-1);}
}
static bool boundary(){
    for(unsigned i=0;i<128;++i){
        neutral();
        const float q=(float)(i%16u)*0.25f;
        coeff[4].set(1.0f,0.0f,-0.0f,0.0f);
        future[4].set(1.0f,0.0f,-0.0f,0.125f);
        const vec3_t v((i&1u)?q:-q,-0.0f,0.0f);
        const float rad=(i&2u)?0.25f:-0.0f,dist=(i&4u)?q:-0.0f;
        const unsigned n=i%7u;const bool refresh=i%3u==0;
        const vec4_t*p=refresh?future:coeff;const unsigned active=refresh?6u:n;
        bool want=oracle(p,active,v,rad,dist)==2;
        if(!ck(sets[0](coeff,future,n,refresh)&&sets[1](coeff,future,n,refresh)))return false;
        if(!pair(v,rad,dist,want))return false;
        if(!ck(verifies[0](p,future,active,refresh?1u:0u)&&verifies[1](p,future,active,refresh?1u:0u)))return false;
        ++r.boundary;
    }
    return true;
}
static void setup(unsigned p,volatile distance_row_t&row){
    neutral();
    if(p==0||p==3||p==4)coeff[4].set(1,0,0,0);
    if(p==2)coeff[0].set(1,0,0,0);
    if(p==4)coeff[0].set(0,1,0,0);
    memcpy(future,coeff,sizeof(coeff));
    for(unsigned i=0;i<N;++i){
        float x=(float)(i%32u)*.25f,y=(float)(i%12u)*.25f,z=(float)(i%7u)*.125f,d=4.0f;
        if(p==0){x+=20.0f;d=0.0f;}
        if(p==2||p==3)x=-20.0f-x;
        if(p==4){
            switch(i&3u){
            case 0:x=20.0f;y=2.0f;d=0.0f;break;
            case 1:x=2.0f;y=-2.0f;d=10.0f;break;
            case 2:x=-2.0f;y=2.0f;d=10.0f;break;
            default:x=2.0f;y=2.0f;d=10.0f;break;
            }
        }
        pos[i].set(x,y,z);
        radius[i]=(p==4)?0.25f:((i&7u)?0.25f:-0.0f);
        distance_limit[i]=d;
        unsigned t=oracle(coeff,6,pos[i],radius[i],d);
        truth[i]=(t==2);
        if(t==0)++row.distance_reject;else if(t==1)++row.sphere_reject;else ++row.visible;
    }
    memcpy(saved_pos,pos,sizeof(pos));memcpy(saved_radius,radius,sizeof(radius));memcpy(saved_distance,distance_limit,sizeof(distance_limit));
}
static bool one(unsigned p,volatile distance_row_t&row){
    row.profile=p;row.points=N;row.reps=REPS;
    setup(p,row);
    const uint32_t counts[PROFILES][3]={{512,0,0},{0,0,512},{0,512,0},{0,512,0},{128,256,128}};
    if(!ck(row.distance_reject==counts[p][0]&&row.sphere_reject==counts[p][1]&&row.visible==counts[p][2]))return false;
    if(!ck(sets[0](coeff,future,6,false)&&sets[1](coeff,future,6,false)))return false;
    for(unsigned i=0;i<N;++i){if(!pair(pos[i],radius[i],distance_limit[i],!!truth[i]))return false;row.verified+=2;}
    if(!ck(verifies[0](coeff,future,6,0)&&verifies[1](coeff,future,6,0)))return false;
    const unsigned order[]={0,1,1,0};
    for(unsigned a=0;a<4;++a){
        const unsigned k=order[a];const scan_fn fn=scans[k];uint32_t positives=0;
        const fp_t pre=fp();const uint64_t start=KeQueryPerformanceCounter();
        for(unsigned j=0;j<REPS;++j)for(unsigned i=0;i<N;++i)positives+=(uint32_t)fn(pos[i],radius[i],distance_limit[i]);
        const uint64_t stop=KeQueryPerformanceCounter();
        if(!ck(stop>start)||!ck(positives==row.visible*REPS)||!ck(controls(pre,fp())))return false;
        row.calls[a]=N*REPS;row.positives[a]=positives;
        const uint64_t ticks=stop-start;row.ticks[a][0]=(uint32_t)ticks;row.ticks[a][1]=(uint32_t)(ticks>>32);
        for(unsigned i=0;i<N;++i){if(!ck(fn(pos[i],radius[i],distance_limit[i])==!!truth[i]))return false;++row.verified;}
        if(!ck(verifies[k](coeff,future,6,0)&&!memcmp(pos,saved_pos,sizeof(pos))&&!memcmp(radius,saved_radius,sizeof(radius))&&!memcmp(distance_limit,saved_distance,sizeof(distance_limit))))return false;
    }
    if(!ck(row.verified==6u*N))return false;
    ++r.rows;return true;
}
int main(){
    r.status=3;const uint64_t freq=KeQueryPerformanceFrequency();
    r.frequency_lo=(uint32_t)freq;r.frequency_hi=(uint32_t)(freq>>32);
    const fp_t f=fp();
    bool ok=ck(freq!=0)&&ck((f.cw&0x0c3fu)==0x003fu&&(f.cw&0x0300u)!=0x0100u&&(f.mx&0x7f80u)==0x1f80u)&&boundary();
    for(unsigned p=0;p<PROFILES&&ok;++p)ok=one(p,r.row[p]);
    if(ok)ok=ck(r.rows==PROFILES&&r.boundary==128u);
    r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
