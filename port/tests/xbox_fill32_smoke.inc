
static uint32_t state=0x46bc2197u;
static unsigned checks,cases,words,zero_cases;
static uint32_t next(){
    state^=state<<13;state^=state>>17;state^=state<<5;return state;
}
static void check(bool ok,unsigned n,unsigned residue,uint32_t value,unsigned index){
    ++checks;
    if(!ok){printf("FAIL case=%u n=%u residue=%u value=%08x index=%u check=%u\n",cases,n,residue,value,index,checks);abort();}
}
static uint32_t guard_word(unsigned i,uint32_t salt){
    return (uint32_t)i*0x9e3779b9u ^ salt ^ 0x41d599a1u;
}
static void set_bits(int *p,uint32_t v){memcpy(p,&v,4);}
static uint32_t get_bits(const int *p){uint32_t v;memcpy(&v,p,4);return v;}
static void control(uint32_t &mx,unsigned short &cw){
    __asm__ volatile("stmxcsr %0":"=m"(mx));
    __asm__ volatile("fnstcw %0":"=m"(cw));
}
static void run(unsigned n,unsigned residue,uint32_t value,uint32_t salt){
    ++cases; const unsigned count=n+16,start=4+residue;
    int *p=(int *)malloc(count*sizeof(int));
    check(p!=0,n,residue,value,0xffffffffu);
    check(((uintptr_t)(p+start)&15u)==4u*residue,n,residue,value,0xfffffffeu);
    for(unsigned i=0;i<count;++i)set_bits(p+i,guard_word(i,salt));
    int v;set_bits(&v,value);
    uint32_t mx1,mx2;unsigned short cw1,cw2;
    control(mx1,cw1);
    v_memset32(p+start,v,(int)n);
    control(mx2,cw2);
    check(mx1==mx2,n,residue,value,0xfffffffdu);
    check(cw1==cw2,n,residue,value,0xfffffffcu);
    for(unsigned i=0;i<count;++i){
        uint32_t expect=i>=start&&i-start<n?value:guard_word(i,salt);
        check(get_bits(p+i)==expect,n,residue,value,i); ++words;
    }
    free(p);
}
int main(){
    const uint32_t patterns[]={0u,1u,0xffffffffu,0x80000000u,0x7fffffffu,0x55555555u,0xaaaaaaaau,0x01010101u,0x00010000u,0xdeadbeefu,0x7fc00000u,0xff800000u,0x00000080u,0x12345678u,0xff000000u,0x00ffffffu};
    const unsigned sizes[]={129,255,256,257,511,512,513,1023,1024,1025,4095,4096,4097,16383,16384,16385,65535,65536};
    for(unsigned k=0;k<sizeof(patterns)/sizeof(patterns[0]);++k){
        int v;set_bits(&v,patterns[k]);uint32_t mx1,mx2;unsigned short cw1,cw2;
        control(mx1,cw1);v_memset32(0,v,0);control(mx2,cw2);
        check(mx1==mx2,0,0,patterns[k],0xfffffffdu);check(cw1==cw2,0,0,patterns[k],0xfffffffcu);++zero_cases;
    }
    for(unsigned n=0;n<=128;++n)for(unsigned r=0;r<4;++r)
        for(unsigned k=0;k<sizeof(patterns)/sizeof(patterns[0]);++k)
            run(n,r,patterns[k],next());
    for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);++i)for(unsigned r=0;r<4;++r)
        for(unsigned k=0;k<4;++k){
            uint32_t v=next(),salt=next();run(sizes[i],r,v,salt);
        }
    for(unsigned k=0;k<2048;++k){
        unsigned n=next()%2049u,r=next()&3u;uint32_t v=next(),salt=next();run(n,r,v,salt);
    }
    printf("PASS %u checks / %u cases / %u words / %u zero-null\n",checks,cases,words,zero_cases);
    return 0;
}
