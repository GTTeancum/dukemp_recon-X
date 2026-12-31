static unsigned long checks;
#define CHECK(x) do{++checks;if(!(x)){printf("HOLD %lu\n",checks);return 1;}}while(0)
static uint32_t rng=17;
static uint32_t draw(){rng=rng*1664525u+1013904223u;return rng;}
static uint32_t ref_color(uint32_t a,uint32_t b,unsigned op){
    uint32_t r=0;
    for(unsigned k=0;k<4;++k) {
        const unsigned x=(a>>(k*8))&255u;
        const unsigned y=(b>>(k*8))&255u;
        unsigned v;
        if(op>=2)v=x*y/256u;
        else if(op==1&&k==3)v=x;
        else v=x+y>255u?255u:x+y;
        r|=(uint32_t)v<<(8*k);
    }
    return r;
}
static void call(unsigned op,uint32_t *d,const uint32_t *a,const uint32_t *b,uint32_t c,unsigned n){
    switch(op) {
    case 0:case 4:default_rgb_stream_add(d,a,op==4?0:b,n);break;
    case 1:case 5:default_rgb_stream_add_noalpha(d,a,op==5?0:b,n);break;
    case 2:case 6:default_rgb_stream_scale(d,a,op==6?0:b,n);break;
    case 3:default_rgb_stream_scale_const(d,a,c,n);break;
    }
}
static uint32_t expect(uint32_t a,uint32_t b,uint32_t c,unsigned op){
    return ref_color(a,op==3?c:op>=4?0:b,op>=4?op-4:op);
}
static unsigned short control(){unsigned short v;__asm__ volatile("fnstcw %0":"=m"(v));return v;}
static double float_probe(){
    double a=1.5,b=2.25,r;
    __asm__ volatile("fldl %1\n\tfaddl %2\n\tfstpl %0":"=m"(r):"m"(a),"m"(b):"st");
    return r;
}
static int full_pairs(){
    for(unsigned k=0;k<4;++k)for(unsigned x=0;x<256;++x)for(unsigned y=0;y<256;++y){
        uint32_t a[4],b[4],qa[4],qb[4],d[4];
        const unsigned s=k*8;
        const uint32_t m=255u<<s;
        for(unsigned i=0;i<4;++i){qa[i]=a[i]=(draw()&~m)|(x<<s);qb[i]=b[i]=(draw()&~m)|(y<<s);}
        for(unsigned op=0;op<4;++op){
            const unsigned short cw=control();
            call(op,d,a,b,qb[0],4);
            for(unsigned i=0;i<4;++i){
                CHECK(d[i]==expect(qa[i],qb[i],qb[0],op));
                CHECK(a[i]==qa[i]);CHECK(b[i]==qb[i]);
            }
            CHECK(float_probe()==3.75&&control()==cw);
        }
    }
    return 0;
}
static int overlaps(){
    // All ranges live within this ordinary allocated array. The old port
    // snapshots groups of four, even when different ranges overlap.
    static const unsigned offsets[][3]={{8,48,88},{8,48,8},{8,48,48},{8,48,9},{8,48,7},
        {8,9,10},{9,8,7},{8,8,8},{8,8,9},{8,48,89}};
    static const uint32_t factors[]={0,0xffffffffu,0x807f00ffu,0x12345678u};
    for(unsigned t=0;t<10;++t)for(unsigned n=0;n<=32;++n)
    for(unsigned op=0;op<7;++op)for(unsigned pat=0;pat<4;++pat){
        uint32_t actual[128],expected[128];
        for(unsigned i=0;i<128;++i)actual[i]=expected[i]=draw();
        const unsigned ia=offsets[t][0],ib=offsets[t][1],id=offsets[t][2];
        const uint32_t c=factors[pat];
        for(unsigned p=0;p<n;){
            unsigned m=n-p<4?n-p:4;
            uint32_t x[4],y[4];
            for(unsigned i=0;i<m;++i){x[i]=expected[ia+p+i];y[i]=expected[ib+p+i];}
            for(unsigned i=0;i<m;++i)expected[id+p+i]=expect(x[i],y[i],c,op);
            p+=m;
        }
        const unsigned short cw=control();
        call(op,actual+id,actual+ia,actual+ib,c,n);
        for(unsigned i=0;i<128;++i)CHECK(actual[i]==expected[i]);
        CHECK(float_probe()==3.75&&control()==cw);
    }
    return 0;
}
static int exact_extents(){
    for(unsigned op=0;op<7;++op) {
        const unsigned short cw=control();
        call(op,0,0,0,0,0);
        CHECK(float_probe()==3.75&&control()==cw);
    }
    for(unsigned n=1;n<=7;++n) {
        uint32_t *a=(uint32_t *)malloc(n*sizeof(uint32_t));
        uint32_t *b=(uint32_t *)malloc(n*sizeof(uint32_t));
        uint32_t *d=(uint32_t *)malloc(n*sizeof(uint32_t));
        CHECK(a&&b&&d);
        for(unsigned op=0;op<7;++op)for(unsigned j=0;j<32;++j) {
            uint32_t qa[7],qb[7];
            const uint32_t c=draw();
            for(unsigned i=0;i<n;++i){qa[i]=a[i]=draw();qb[i]=b[i]=draw();}
            const unsigned short cw=control();
            call(op,d,a,b,c,n);
            for(unsigned i=0;i<n;++i){
                CHECK(d[i]==expect(qa[i],qb[i],c,op));CHECK(a[i]==qa[i]);CHECK(b[i]==qb[i]);
            }
            CHECK(float_probe()==3.75&&control()==cw);
        }
        free(a);free(b);free(d);
    }
    return 0;
}
int main(){
    if(full_pairs()||overlaps()||exact_extents())return 1;
    printf("PASS %lu\n",checks);
    return checks!=14843846ul;
}
