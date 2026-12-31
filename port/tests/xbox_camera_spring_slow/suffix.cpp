#include <cstring>
#include <cfloat>
static unsigned normal_checks=0,slow_checks=0,hold_checks=0;
#define CHECK(x) do{if(!(x)){std::printf("HOLD line %d normal%u slow%u reject%u\n",__LINE__,normal_checks,slow_checks,hold_checks);return 1;}}while(0)
static uint32_t rng=1234567;
static float rnd(){rng=rng*1664525u+1013904223u;return (float)((int)(rng%20001u)-10000)/31.0f;}
static bool bits(const vec3_t&a,const vec3_t&b){return !std::memcmp(a.x,b.x,12);}
static bool closev(float a,long double b){return std::isfinite(a)&&std::fabs((long double)a-b)<=std::fmax(.00015L,std::fabs(b)*.00003L);}
int main(){
    game_module_t g;
    const float dtv[]={0.0f,1.f/120,1.f/60,1.f/30,.1f,.2f};
    const float kv[]={2.5f,5.f,7.f},dv[]={.1f,.3f,.2f},mv[]={.001f,1.f,50.f};
    for(float dt:dtv)for(float k:kv)for(float d:dv)for(float m:mv)for(unsigned n=0;n<127;++n){
        vec3_t pos(rnd(),rnd(),rnd()),target(rnd(),rnd(),rnd()),old(rnd(),rnd(),rnd());
        vec3_t a,b;g.apply_camera_spring(&a,pos,target,old,k,d,m,dt);
        candidate(&b,pos,target,old,k,d,m,dt);CHECK(bits(a,b));++normal_checks;
        a=b=pos;g.apply_camera_spring(&a,a,target,old,k,d,m,dt);
        candidate(&b,b,target,old,k,d,m,dt);CHECK(bits(a,b));++normal_checks;
    }
    const float slow[]={std::nextafter(.2f,1.f),.25f,.3f,.4f,std::nextafter(.4f,1.f),.45f,.5f};
    const float coeff[][2]={{2.5f,.1f},{5.f,.1f},{5.f,.3f}};
    for(float dt:slow)for(auto &kd:coeff)for(float m:mv)for(unsigned axis=0;axis<3;++axis)for(int sign:{-1,1}){
        vec3_t pos,target;pos.x[axis]=sign*100.f;
        long double radius=100;unsigned sub=dt<=.4f?2:3;
        for(unsigned n=0;n<8;++n){
            CHECK(port_xbox_camera_spring_slow(&pos,pos,target,target,kd[0],kd[1],m,dt));
            for(unsigned t=0;t<sub;++t)if(radius>=m)
                radius=m+(radius-m)*(1-(long double)kd[0]*(long double)dt/sub);
            CHECK(closev(pos.x[axis],sign*radius)&&pos.x[(axis+1)%3]==0&&pos.x[(axis+2)%3]==0);
            ++slow_checks;
        }
        CHECK(std::fabs(pos.x[axis])<=100.f&&std::fabs(pos.x[axis])<=m+4.f);
    }
    for(float dt:slow)for(auto &kd:coeff)for(float m:mv)for(unsigned n=0;n<127;++n){
        vec3_t pos(rnd(),rnd(),rnd()),target(rnd(),rnd(),rnd()),old(rnd(),rnd(),rnd()),a;
        CHECK(port_xbox_camera_spring_slow(&a,pos,target,old,kd[0],kd[1],m,dt));
        long double p[3],v[3],q[3];
        for(unsigned j=0;j<3;++j){p[j]=pos.x[j];q[j]=target.x[j];v[j]=((long double)old.x[j]-q[j])*dt;}
        unsigned sub=dt<=.4f?2:3;
        for(unsigned k=0;k<sub;++k){
            long double delta[3],s=0,d=0;
            for(unsigned j=0;j<3;++j){delta[j]=p[j]-q[j];s+=delta[j]*delta[j];d+=v[j]*delta[j];}
            long double len=std::sqrt(s);
            if(len>=m){long double force=(d/len)*kd[1]+((long double)m-len)*kd[0];
                for(unsigned j=0;j<3;++j)p[j]+=(delta[j]/len)*force*(long double)dt/sub;}
        }
        for(unsigned j=0;j<3;++j){CHECK(closev(a.x[j],p[j]));++slow_checks;}
    }
    vec3_t pos(7,3,-9),target(1,2,3),old(0,0,0),a(99,98,97),sentinel=a,b;
    for(float dt:{0.f,.2f,.51f,-.1f}){CHECK(!port_xbox_camera_spring_slow(&a,pos,target,old,5,.1f,.001f,dt)&&bits(a,sentinel));++hold_checks;}
    for(float bad:{0.f,7.f,-1.f}){CHECK(!port_xbox_camera_spring_slow(&a,pos,target,old,bad,.1f,.001f,.5f)&&bits(a,sentinel));++hold_checks;}
    CHECK(!port_xbox_camera_spring_slow(&a,pos,target,old,5,.2f,.001f,.5f)&&bits(a,sentinel));++hold_checks;
    CHECK(!port_xbox_camera_spring_slow(&a,pos,target,old,5,.1f,0,.5f)&&bits(a,sentinel));++hold_checks;
    vec3_t bad(FLT_MAX,FLT_MAX,FLT_MAX);
    CHECK(!port_xbox_camera_spring_slow(&a,bad,target,old,5,.1f,.001f,.5f)&&bits(a,sentinel));++hold_checks;
    CHECK(!port_xbox_camera_spring_slow(&target,pos,target,old,5,.1f,.001f,.5f));++hold_checks;
    CHECK(!port_xbox_camera_spring_slow(&old,pos,target,old,5,.1f,.001f,.5f));++hold_checks;
    for(float dt:slow){
        g.apply_camera_spring(&a,pos,target,old,7,.1f,.001f,dt);
        candidate(&b,pos,target,old,7,.1f,.001f,dt);CHECK(bits(a,b));++normal_checks;
    }
    std::printf("PASS %u normal/fallback bit-exact, %u slow oracle, %u rejected no publication\n",normal_checks,slow_checks,hold_checks);
}
