#include <fenv.h>
#include <errno.h>
static unsigned long checks,cases;
static unsigned long distance_rejects,sphere_rejects,visible_count,dirty_count;
static uint32_t rng=0x8d3ae223u;
static uint32_t draw(){rng=rng*1664525u+1013904223u;return rng;}
static void ck(bool ok,const char *label){++checks;if(!ok){printf("HOLD case=%lu check=%lu %s\n",cases,checks,label);exit(2);}}
static uint32_t bits(const float &x){uint32_t u;memcpy(&u,&x,4);return u;}
static float fb(uint32_t u){float x;memcpy(&x,&u,4);return x;}
static float f32(float x){volatile float y=x;return y;}
static float rnd(){return fb((draw()&0x807fffffu)|((111u+draw()%33u)<<23));}
struct fp_t {uint16_t cw,sw;uint32_t mx;};
static fp_t fp(){fp_t f;__asm__ volatile("fnstcw %0\n\tfnstsw %1\n\tstmxcsr %2":"=m"(f.cw),"=m"(f.sw),"=m"(f.mx)::"memory");return f;}
static float signed_dot(const vec4_t&p,const vec3_t&v){
 const float x=f32(p[0]*v[0]),y=f32(p[1]*v[1]),z=f32(p[2]*v[2]);
 return f32(f32(f32(x+y)+z)-p[3]);
}
static unsigned oracle(const vec4_t*p,unsigned n,const vec3_t&v,float r,float d){
 if(f32(signed_dot(p[4],v)-d)>0.0f)return 0;
 for(unsigned i=0;i<n;++i)if(f32(signed_dot(p[i],v)+r)<=0.0f)return 1;
 return 2;
}
static void run(const vec3_t&v,float r,float d,unsigned n,bool refresh){
 ++cases;if(refresh)++dirty_count;
 unsigned char initial[sizeof(planes)],expected[sizeof(planes)],initial_pos[sizeof(v)],saved_pending[sizeof(pending)];
 memcpy(initial,planes,sizeof(planes));memcpy(initial_pos,&v,sizeof(v));memcpy(saved_pending,pending,sizeof(pending));
 const vec4_t *active_planes=refresh?pending:planes;const unsigned active=refresh?6:n;
 memcpy(expected,active_planes,sizeof(planes));
 unsigned want=oracle(active_planes,active,v,r,d);
 if(want==0)++distance_rejects;else if(want==1)++sphere_rejects;else ++visible_count;
 ck(!feclearexcept(FE_ALL_EXCEPT),"clear");
 fenv_t env;ck(!fegetenv(&env),"save env");
 const fp_t pre=fp();
 dirty=refresh;num_planes=n;refreshes=71;port_frustum=marker;
 errno=123;bool b=old_distance(v,r,d);int be=errno;fp_t bf=fp();
 ck(b==(want==2),"old oracle");
 ck(num_planes==active&&!dirty&&refreshes==71+(refresh?1u:0u)&&port_frustum==marker,"old dirty");
 ck(!memcmp(planes,expected,sizeof(planes))&&!memcmp(&v,initial_pos,sizeof(v))&&!memcmp(pending,saved_pending,sizeof(pending)),"old immutable");
 memcpy(planes,initial,sizeof(planes));
 ck(!fesetenv(&env),"restore env");
 dirty=refresh;num_planes=n;refreshes=71;port_frustum=marker;
 errno=123;bool c=new_distance(v,r,d);int ce=errno;fp_t cf=fp();
 ck(c==b,"candidate oracle");
 ck(num_planes==active&&!dirty&&refreshes==71+(refresh?1u:0u)&&port_frustum==marker,"candidate dirty");
 ck(!memcmp(planes,expected,sizeof(planes))&&!memcmp(&v,initial_pos,sizeof(v))&&!memcmp(pending,saved_pending,sizeof(pending)),"candidate immutable");
 ck(be==ce&&be==123,"errno");
 ck((bf.sw&0x3fu)==(cf.sw&0x3fu)&&(bf.mx&0x3fu)==(cf.mx&0x3fu),"sticky");
 ck(bf.cw==pre.cw&&cf.cw==pre.cw&&(bf.mx&~0x3fu)==(pre.mx&~0x3fu)&&(cf.mx&~0x3fu)==(pre.mx&~0x3fu),"control");
 ck((bf.sw&0x3800u)==(pre.sw&0x3800u)&&(cf.sw&0x3800u)==(pre.sw&0x3800u),"stack");
}
static void neutral(){for(unsigned i=0;i<7;++i){planes[i].set(0.0f,0.0f,0.0f,-1.0f);pending[i].set(0.0f,0.0f,0.0f,-1.0f);}}
static void finite_boundary(){
 const float radius[]={0.0f,-0.0f,0.25f,16.0f};
 for(unsigned j=0;j<7;++j)for(unsigned axis=0;axis<3;++axis)for(unsigned sign=0;sign<2;++sign)
 for(unsigned ri=0;ri<4;++ri)for(unsigned m=1;m<=128;++m)for(int off=-2;off<=2;++off){
   neutral();const float mag=(float)m*.25f;vec3_t v(0.0f,-0.0f,0.0f);v[axis]=sign?-mag:mag;
   planes[j][axis]=sign?-1.0f:1.0f;planes[j][3]=fb(bits(f32(mag+radius[ri]))+off);
   run(v,radius[ri],10000.0f,6,false);
 }
 // Independent distance threshold using exactly the original minus-distance
 // operation, including plane4 cull boundary and signed zero.
 for(unsigned axis=0;axis<3;++axis)for(unsigned m=1;m<=512;++m)for(int off=-3;off<=3;++off){
   neutral();vec3_t v(0.0f,-0.0f,0.0f);const float x=(float)m*.125f;v[axis]=x;
   planes[4][axis]=1.0f;planes[4][3]=0.0f;
   run(v,0.25f,fb(bits(x)+off),6,false);
 }
}
static void random_cases(unsigned count){
 for(unsigned i=0;i<count;++i){
    const float x=rnd(),y=rnd(),z=rnd();vec3_t v(x,y,z);
    float r=fb(bits(rnd())&0x7fffffffu),d=rnd();
    for(unsigned j=0;j<7;++j){float a=rnd(),b=rnd(),c=rnd(),w=rnd();planes[j].set(a,b,c,w);a=rnd();b=rnd();c=rnd();w=rnd();pending[j].set(a,b,c,w);}
    const bool refresh=i%19u==0;
    // Some near-exact distance thresholds, not only the uniform random set.
    if(i%4u==0)d=signed_dot((refresh?pending:planes)[4],v);
    run(v,r,d,i%7u,refresh);
 }
}
int main(){
 ck(!fesetround(FE_TONEAREST),"nearest");
 finite_boundary();random_cases(65536);
 const float z[]={0.0f,-0.0f,1.0f,-1.0f,fb(0x7f800000u),fb(0xff800000u),fb(0x7fc12345u),fb(0x7f7fffffu),fb(1u)};
 for(unsigned i=0;i<sizeof(z)/sizeof(z[0]);++i)for(unsigned j=0;j<sizeof(z)/sizeof(z[0]);++j)for(unsigned n=0;n<=6;++n){
    neutral();vec3_t v(z[i],z[j],-0.0f);planes[4].set(z[j],1.0f,0.0f,z[i]);pending[4]=planes[4];
    run(v,z[i],z[j],n,(i+j+n)%3u==0);
 }
 const int modes[]={FE_DOWNWARD,FE_UPWARD,FE_TOWARDZERO};
 for(unsigned i=0;i<3;++i){ck(!fesetround(modes[i]),"rounding");random_cases(1024);}
 ck(!fesetround(FE_TONEAREST),"reset nearest");
 ck(distance_rejects+sphere_rejects+visible_count==cases&&dirty_count>0&&distance_rejects&&sphere_rejects&&visible_count,"all outcomes");
 printf("PASS checks=%lu cases=%lu dist=%lu sphere=%lu visible=%lu refresh=%lu\n",checks,cases,distance_rejects,sphere_rejects,visible_count,dirty_count);return 0;
}
