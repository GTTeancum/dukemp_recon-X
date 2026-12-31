static unsigned long checks;
#define CHECK(x) do{++checks;if(!(x)){printf("HOLD %lu\n",checks);return 1;}}while(0)
static uint32_t prng=17;
static uint32_t draw(){prng=prng*1664525u+1013904223u;return prng;}
static uint32_t reference(uint32_t a,uint32_t b,unsigned op){
 uint32_t r=0;
 for(unsigned k=0;k<4;++k){
   const unsigned x=(a>>(8*k))&255u,y=(b>>(8*k))&255u;
   unsigned v=op==0?(x+y>255u?255u:x+y):op==1?(x>y?x-y:0u):(x*y)/256u;
   r|=(uint32_t)v<<(8*k);
 }
 return r;
}
static unsigned short control(){unsigned short v;__asm__ volatile("fnstcw %0":"=m"(v));return v;}
static double float_probe(){
 double a=1.5,b=2.25,r;
 __asm__ volatile("fldl %1\n\tfaddl %2\n\tfstpl %0":"=m"(r):"m"(a),"m"(b):"st");
 return r;
}
static int verify(uint32_t a,uint32_t b){
 const unsigned short cw=control();
 CHECK(rgb_add(a,b)==reference(a,b,0));
 CHECK(float_probe()==3.75&&control()==cw);
 CHECK(rgb_sub(a,b)==reference(a,b,1));
 CHECK(float_probe()==3.75&&control()==cw);
 CHECK(rgb_scale(a,b)==reference(a,b,2));
 CHECK(float_probe()==3.75&&control()==cw);
 return 0;
}
int main(){
 for(unsigned k=0;k<4;++k)for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){
   const unsigned shift=k*8u;
   const uint32_t mask=255u<<shift;
   const uint32_t x=(draw()&~mask)|(a<<shift);
   const uint32_t y=(draw()&~mask)|(b<<shift);
   if(verify(x,y))return 1;
 }
 for(unsigned i=0;i<65536;++i){
   const uint32_t a=draw(),b=draw();if(verify(a,b))return 1;
 }
 const uint32_t edge[]={0,0xffffffffu,0x80808080u,0x7f7f7f7fu,0x00ff00ffu,0xff00ff00u};
 for(unsigned i=0;i<6;++i)for(unsigned j=0;j<6;++j)if(verify(edge[i],edge[j]))return 1;
 printf("PASS %lu\n",checks);return checks!=1966296ul;
}
