static unsigned long checks,cases;
#define CHECK(x) do{++checks;if(!(x)){printf("HOLD %lu case %lu\n",checks,cases);return 1;}}while(0)
static uint32_t rng=37;
static unsigned char draw(){rng=rng*1664525u+1013904223u;return (unsigned char)(rng>>24);}
static unsigned char pattern(unsigned i,uint32_t seed){
    uint32_t v=(uint32_t)i*0x9e3779b9u+seed;v^=v>>11;v*=0x85ebca6bu;
    return (unsigned char)(v>>24);
}
static int small(){
    const unsigned len=64;
    for(unsigned s=0;s<len;++s)for(unsigned d=0;d<len;++d){
        const unsigned max=len-(s>d?s:d);
        for(unsigned n=0;n<=max;++n){
            ++cases;
            unsigned char a[len],before[len];
            for(unsigned i=0;i<len;++i)a[i]=before[i]=draw();
            CHECK(cpu_memcpy(a+d,a+s,n)==a+d);
            for(unsigned i=0;i<len;++i){
                const unsigned char expected=i>=d&&i-d<n?before[s+i-d]:before[i];
                CHECK(a[i]==expected);
            }
        }
    }
    return 0;
}
static int large(){
    const unsigned sizes[]={15,16,17,31,32,33,63,64,65,127,128,129,255,256,257,
        1023,1024,1025,4095,4096,4097,16383,16384,16385,65535,65536,65537,262144};
    const int shifts[]={-33,-17,-16,-15,-7,-4,-3,-1,0,1,3,4,7,15,16,17,33};
    for(unsigned k=0;k<sizeof(sizes)/sizeof(*sizes);++k)
    for(unsigned j=0;j<sizeof(shifts)/sizeof(*shifts);++j){
        ++cases;
        const unsigned n=sizes[k],prefix=32+j%16;
        const int gap=shifts[j];
        const unsigned d=prefix+(gap>0?(unsigned)gap:0);
        const unsigned s=prefix+(gap<0?(unsigned)(-gap):0);
        const unsigned len=n+(d>s?d:s);
        unsigned char *a=(unsigned char *)malloc(len);
        unsigned char *before=(unsigned char *)malloc(len);
        CHECK(a&&before);
        for(unsigned i=0;i<len;++i)a[i]=before[i]=draw();
        CHECK(cpu_memcpy(a+d,a+s,n)==a+d);
        for(unsigned i=0;i<len;++i){
            const unsigned char expected=i>=d&&i-d<n?before[s+i-d]:before[i];
            CHECK(a[i]==expected);
        }
        free(a);free(before);
    }
    return 0;
}
static int separate_pair(unsigned n,unsigned sa,unsigned da){
    // Exact independent ordinary allocations: no bytes past either extent.
    unsigned char *a=(unsigned char *)malloc(sa+n);
    unsigned char *b=(unsigned char *)malloc(da+n);
    CHECK(a&&b);
    for(unsigned direction=0;direction<2;++direction){
        ++cases;
        uint32_t as=0x12345678u+direction*0x1e2d3c4bu+n;
        uint32_t bs=0xaabbccddu-direction*0x23456789u-n;
        for(unsigned i=0;i<sa+n;++i)a[i]=pattern(i,as);
        for(unsigned i=0;i<da+n;++i)b[i]=pattern(i,bs);
        if(direction==0){
            CHECK(cpu_memcpy(b+da,a+sa,n)==b+da);
            for(unsigned i=0;i<sa+n;++i)CHECK(a[i]==pattern(i,as));
            for(unsigned i=0;i<da+n;++i)
                CHECK(b[i]==(i<da?pattern(i,bs):pattern(sa+i-da,as)));
        } else {
            CHECK(cpu_memcpy(a+sa,b+da,n)==a+sa);
            for(unsigned i=0;i<da+n;++i)CHECK(b[i]==pattern(i,bs));
            for(unsigned i=0;i<sa+n;++i)
                CHECK(a[i]==(i<sa?pattern(i,as):pattern(da+i-sa,bs)));
        }
    }
    free(a);free(b);
    return 0;
}
static int separate(){
    const unsigned sizes[]={1,2,3,4,5,7,8,9,15,16,17,31,32,33,63,64,65,127,128,129,
        4095,4096,4097,65535,65536,65537};
    for(unsigned k=0;k<sizeof(sizes)/sizeof(*sizes);++k)
    for(unsigned i=0;i<16;++i)
        if(separate_pair(sizes[k],i,(i*5+3)&15u))return 1;
    for(unsigned i=0;i<4;++i)if(separate_pair(1048576u,i*5,(i*7+1)&15u))return 1;
    return 0;
}
int main(){
    if(small()||large()||separate())return 1;
    printf("PASS %lu cases %lu\n",checks,cases);
    return checks!=45234540ul||cases!=94852ul;
}
