#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <errno.h>
extern "C" void duke_projection_old_set(const projection_input_t *);
extern "C" void duke_projection_new_set(const projection_input_t *);
extern "C" void duke_projection_old_calc(matrix_t *);
extern "C" void duke_projection_new_calc(matrix_t *);
typedef void (*set_fn)(const projection_input_t *);
typedef void (*calc_fn)(matrix_t *);
static const set_fn setters[]={duke_projection_old_set,duke_projection_new_set};
static const calc_fn calculators[]={duke_projection_old_calc,duke_projection_new_calc};
struct fp_t {uint16_t cw,sw;uint32_t mx;};
static fp_t fp(){fp_t f;__asm__ volatile("fnstcw %0\n\tfnstsw %1\n\tstmxcsr %2":"=m"(f.cw),"=m"(f.sw),"=m"(f.mx)::"memory");return f;}
enum {N=32,PROFILES=5,CALLS=65536};
struct projection_row_t {
 uint32_t profile,repetitions,rounds,verified,expected_digest;
 uint32_t calls[4],digest[4],ticks[4][2];
};
struct projection_receipt_t {
 uint32_t magic[4],version,size,sequence,status,checks,hold,rows,frequency_lo,frequency_hi,cw,mx_control;
 projection_row_t row[PROFILES];
};
typedef char projection_receipt_layout[(sizeof(projection_receipt_t)==480)?1:-1];
extern "C" {__attribute__((aligned(16))) volatile projection_receipt_t duke_projection_native={
 {0x454b5544u,0x4a4f5250u,0x314c4758u,0x54504352u},1,sizeof(projection_receipt_t)
};}
static volatile projection_receipt_t &r=duke_projection_native;
static projection_input_t inputs[N],saved[N];
static matrix_t expected[N];
static bool ck(bool ok){if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;}
static bool controls(fp_t a,fp_t b){return a.cw==b.cw&&(a.mx&~0x3fu)==(b.mx&~0x3fu)&&(a.sw&0x3800u)==(b.sw&0x3800u);}
static bool sticky(fp_t a,fp_t b){return (a.sw&0x3fu)==(b.sw&0x3fu)&&(a.mx&0x3fu)==(b.mx&0x3fu);}
static uint32_t bits(const float &f){uint32_t v;__builtin_memcpy(&v,&f,4);return v;}
static uint32_t digest_step(uint32_t d,const matrix_t &m,unsigned i,unsigned j){return (d^bits(m.data[(i+j)&15u]))*16777619u;}
static void setup(unsigned p){
 for(unsigned i=0;i<N;++i){
   projection_input_t &a=inputs[i];
   a.workspace.l=(float)((int)(i%7u)-3)*3.25f;
   a.workspace.b=(float)((int)(i%5u)-2)*2.5f;
   const float width=p==1?640.0f:(p==4?20000.0f:1280.0f);
   const float height=p==1?480.0f:(p==4?12000.0f:720.0f);
   a.workspace.r=a.workspace.l+width;a.workspace.t=a.workspace.b+height;
   a.projection.z_near=1.0f+(float)(i%9u)*.5f;
   a.projection.z_far=4000.0f+(float)(p*N+i)*32.0f;
   a.projection.fov=40.0f+(float)i;
   a.depth=p==2?2:1;a.xedge=p==2?4.0f/3.0f:1.0f;a.yedge=1.0f;
 }
 memcpy(saved,inputs,sizeof(inputs));
}
static bool verify_pair(unsigned i,volatile projection_row_t&row,bool make_expected){
 matrix_t a,b;
 memset(&a,0xa5,sizeof(a));memset(&b,0x5a,sizeof(b));
 setters[0](inputs+i);setters[1](inputs+i);
 const fp_t pre=fp();errno=123;calculators[0](&a);const fp_t ba=fp();const int be=errno;
 errno=123;calculators[1](&b);const fp_t ca=fp();const int ce=errno;
 if(!ck(be==123&&ce==be)||!ck(controls(pre,ba)&&controls(pre,ca))||!ck(sticky(ba,ca)))return false;
 for(unsigned k=0;k<16;++k)if(!ck(bits(a.data[k])==bits(b.data[k])))return false;
 if(!ck(a.data[0]>0&&a.data[5]>0&&bits(a.data[11])==0x3f800000u&&bits(a.data[15])==0))return false;
 if(make_expected)expected[i]=a;
 else if(!ck(!memcmp(&a,&expected[i],sizeof(a))))return false;
 ++row.verified;return true;
}
static bool one(unsigned p,volatile projection_row_t&row){
 setup(p);row.profile=p;const unsigned reps=p==3?8u:2048u,rounds=CALLS/(N*reps);
 row.repetitions=reps;row.rounds=rounds;
 for(unsigned i=0;i<N;++i){
  if(!verify_pair(i,row,true)||!verify_pair(i,row,false))return false;
 }
 uint32_t desired=2166136261u;
 for(unsigned round=0;round<rounds;++round)for(unsigned i=0;i<N;++i)for(unsigned j=0;j<reps;++j)desired=digest_step(desired,expected[i],i,j);
 row.expected_digest=desired;
 const unsigned order[]={0,1,1,0};
 for(unsigned arm=0;arm<4;++arm){
  const unsigned k=order[arm];uint32_t actual=2166136261u;matrix_t m;
  const fp_t pre=fp();const uint64_t start=KeQueryPerformanceCounter();
  for(unsigned round=0;round<rounds;++round)for(unsigned i=0;i<N;++i){
   setters[k](inputs+i);
   for(unsigned j=0;j<reps;++j){calculators[k](&m);actual=digest_step(actual,m,i,j);}
  }
  const uint64_t stop=KeQueryPerformanceCounter();
  if(!ck(stop>start)||!ck(actual==desired)||!ck(controls(pre,fp()))||!ck(!memcmp(inputs,saved,sizeof(inputs))))return false;
  const uint64_t dt=stop-start;row.calls[arm]=CALLS;row.digest[arm]=actual;row.ticks[arm][0]=(uint32_t)dt;row.ticks[arm][1]=(uint32_t)(dt>>32);
  for(unsigned i=0;i<N;++i)if(!verify_pair(i,row,false))return false;
 }
 if(!ck(row.verified==6u*N))return false;
 ++r.rows;return true;
}
int main(){
 r.status=3;const uint64_t freq=KeQueryPerformanceFrequency();r.frequency_lo=(uint32_t)freq;r.frequency_hi=(uint32_t)(freq>>32);
 const fp_t f=fp();r.cw=f.cw;r.mx_control=f.mx&~0x3fu;
 bool ok=ck(freq!=0)&&ck((f.cw&0x0c3fu)==0x003fu&&(f.cw&0x0300u)!=0x0100u&&(f.mx&0x7f80u)==0x1f80u);
 for(unsigned p=0;p<PROFILES&&ok;++p)ok=one(p,r.row[p]);
 if(ok)ok=ck(r.rows==PROFILES);
 r.status=ok?1u:2u;__atomic_store_n(&r.sequence,2u,__ATOMIC_RELEASE);
 for(;;)Sleep(1000);
}
