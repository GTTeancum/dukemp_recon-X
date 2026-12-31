static unsigned long checks,cases;
#define CHECK(v) do{++checks;if(!(v)){printf("HOLD %lu case %lu\n",checks,cases);return 1;}}while(0)
static uint32_t rng=0x7134a5d9u;
static uint32_t draw(){rng=rng*1664525u+1013904223u;return rng;}
static float from_bits(uint32_t u){float v;memcpy(&v,&u,4);return v;}
static uint32_t bits(float v){uint32_t u;memcpy(&u,&v,4);return u;}
static float random_finite(){
    const uint32_t m=draw()&0x807fffffu;
    return from_bits(m|((111u+draw()%33u)<<23));
}
static void fill_plane(vec4_t &p){
    const float a=random_finite();
    const float b=random_finite();
    const float c=random_finite();
    const float d=random_finite();
    p.set(a,b,c,d);
}
static float round32(float x){volatile float v=x;return v;}
static float dot(const vec4_t &p,const vec3_t &v){
    const float x=round32(p[0]*v[0]),y=round32(p[1]*v[1]),z=round32(p[2]*v[2]);
    return round32(round32(x+y)+z);
}
static bool oracle(const vec4_t *p,unsigned n,const vec3_t &v,float r){
    for(unsigned i=0;i<n;++i){
        const float d=round32(dot(p[i],v)-p[i][3]);
        const float e=round32(d+r);
        if(e<=0.0f)return false;
    }
    return true;
}
static int run(const vec3_t &v,float r,unsigned n,bool refresh){
    ++cases;
    unsigned char old_pos[sizeof(v)],want_planes[sizeof(planes)];
    memcpy(old_pos,&v,sizeof(v));
    const vec4_t *expected=refresh?pending:planes;
    memcpy(want_planes,expected,sizeof(want_planes));
    const unsigned old_refresh=refreshes,active=refresh?6:n;
    const bool want=oracle(expected,active,v,r);
    num_planes=n;dirty=refresh;port_frustum=marker;
    CHECK(rend_sphere_visible(v,r)==want);
    CHECK(num_planes==active);
    CHECK(!dirty);
    CHECK(refreshes==old_refresh+(refresh?1u:0u));
    CHECK(port_frustum==(refresh?(const float (*)[4])planes:marker));
    CHECK(!memcmp(old_pos,&v,sizeof(v)));
    CHECK(!memcmp(want_planes,planes,sizeof(want_planes)));
    return 0;
}
static int boundary(){
    const float radius[]={0.0f,-0.0f,0.25f,16.0f};
    for(unsigned reject=0;reject<6;++reject)for(unsigned axis=0;axis<3;++axis)
    for(unsigned sign=0;sign<2;++sign)for(unsigned ri=0;ri<4;++ri)
    for(unsigned m=1;m<=256;++m)for(int off=-2;off<=2;++off){
        const float mag=(float)m*0.25f,rad=radius[ri];
        vec3_t pos(0.0f,-0.0f,0.0f);
        pos[axis]=sign?-mag:mag;
        for(unsigned j=0;j<7;++j)planes[j].set(0.0f,0.0f,0.0f,-1.0f);
        planes[reject][axis]=sign?-1.0f:1.0f;
        planes[reject][3]=from_bits(bits(round32(mag+rad))+off);
        if(run(pos,rad,6,false))return 1;
    }
    return 0;
}
static int random_cases(){
    for(unsigned n=0;n<65536;++n){
        const float x=random_finite(),y=random_finite(),z=random_finite();
        vec3_t pos(x,y,z);
        const float rad=from_bits(bits(random_finite())&0x7fffffffu);
        for(unsigned i=0;i<7;++i){
            fill_plane(planes[i]);fill_plane(pending[i]);
        }
        const bool refresh=n%17u==0;
        vec4_t *test=refresh?pending:planes;
        // Additional near-cancellation cases with general finite coefficients.
        if(n&1u){
            const unsigned j=n%6u;
            const uint32_t u=bits(round32(dot(test[j],pos)+rad));
            const uint32_t v=u+(int)(n%5u)-2;
            const uint32_t e=u&0x7f800000u,ve=v&0x7f800000u;
            if(e>=0x00800000u&&e<0x7f000000u&&ve>=0x00800000u&&ve<0x7f000000u)
                test[j][3]=from_bits(v);
        }
        if(run(pos,rad,n%7u,refresh))return 1;
    }
    return 0;
}
static int zeros(){
    vec3_t v(-0.0f,0.0f,-0.0f);
    for(unsigned i=0;i<7;++i)planes[i].set(0.0f,-0.0f,0.0f,-0.0f);
    for(unsigned i=0;i<=6;++i)for(unsigned s=0;s<2;++s)
        if(run(v,s?-0.0f:0.0f,i,false))return 1;
    return 0;
}
int main(){
    if(boundary()||random_cases()||zeros())return 1;
    printf("PASS %lu cases %lu\n",checks,cases);
    return checks!=1749090ul||cases!=249870ul;
}
