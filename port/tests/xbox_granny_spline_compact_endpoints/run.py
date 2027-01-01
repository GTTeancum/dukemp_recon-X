"""Exact original vs conservative compact endpoint projection; no motion file input."""
import pathlib,json,hashlib,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
old=(r/'src/granny/bspline_motion.cpp').read_text()
assert hashlib.sha256(old.encode()).hexdigest()=='ef9f38644643f47aa9ebc0fae5540ce24d320a51db3b46a68a20d7d2e20e3e2c'
new=old
for f,a,b in json.loads((r/'port/xbox_granny_spline_compact_endpoints_overlay.json').read_text())['changes'][0]['edits']:
    assert f=='src/granny/bspline_motion.cpp' and new.count(a)==1
    new=new.replace(a,b)
assert hashlib.sha256(new.encode()).hexdigest()=='30a42bcbca8c9971a7894651050764f6ca182c028529d961a523b330a31724df'
def methods(s):return s[s.index('real32 bspline_motion::GetDuration()'):s.index('bspline_motion::bspline_motion(uint32 Size, void const *Data)')]
pre=r'''// Positive numeric-only model; no file/parser/game data is exercised.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "granny/array.h"
#include "granny/change_basis.h"
#include "granny/transform.h"
void MemoryCopy(void *a,const void*b,uint32 n){memcpy(a,b,n);}
void MemorySet(void *a,uint8 b,uint32 n){memset(a,b,n);}
'''
cl=r'''struct bspline_motion {
	array<real32> Knots[3],Positions,Rotations,Scales;
	uint32 PositionDegree,RotationDegree,ScaleDegree,PositionKnots,RotationKnots,ScaleKnots;
	real32 GetDuration();
	bool Sample(real64,bool,transform&);
	void ChangeBasis(real32 const*,real32 const*);
};
'''
h=r'''static uint64_t checks,cases,samples,components,span_checks,basis,old_words,new_words;
static void ck(bool ok) {++checks;if(!ok){fprintf(stderr,"HOLD %llu cases=%llu samples=%llu basis=%llu\n",(unsigned long long)checks,(unsigned long long)cases,(unsigned long long)samples,(unsigned long long)basis);abort();}}
static uint32_t bits(float f){uint32_t u;memcpy(&u,&f,4);return u;}
static float makef(uint32_t u){float f;memcpy(&f,&u,4);return f;}
static uint32_t rnd(uint32_t &s){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
static void eq(float a,float b){ck(bits(a)==bits(b));}
static void make_knots(array<float>&a,array<float>&b,unsigned n,uint32_t &seed) {
 if(!n)return;
 a.Allocate(n+5);b.Allocate(n+3);
 float k=float(int(rnd(seed)%25)-12)*0.0625f;
 for(unsigned i=0;i<n;++i){k+=float(2+rnd(seed)%15)*0.125f;a[i+3]=b[i+3]=k;}
 for(int i=2;i>=0;--i){a[i]=a[i+1]-1.0f;b[i]=b[i+1]-1.0f;}
 a[n+3]=a[n+4]=a[n+2];
}
static void make_values(array<float>&a,array<float>&b,unsigned n,unsigned width,bool retain,uint32_t &seed) {
 if(!n)return;
 a.Allocate((n+5)*width);b.Allocate((n+(retain?5:0))*width);
 for(unsigned j=0;j<n;++j)for(unsigned d=0;d<width;++d){
  float v=float(int(rnd(seed)%33)-16)*0.03125f;
  if(width==4&&d==3)v=1.0f+v*0.125f;
  if(width==9&&d%4==0)v+=1.0f;
  if(d==0&&(j%3==0))v=makef(0x80000000u);
  a[(j+3)*width+d]=b[(j+(retain?3:0))*width+d]=v;
 }
 for(unsigned j=0;j<n+5;++j)if(j<3||j>=n+3)for(unsigned d=0;d<width;++d){
  const unsigned at=j<3?3:n+2;
  a[j*width+d]=a[at*width+d];if(retain)b[j*width+d]=b[at*width+d];
 }
}
static void owner(array<float>const&a,array<float>const&b,unsigned width,bool retain) {
 if(!a.GetCount()){ck(!b.GetCount()&&!a.Begin()&&!b.Begin());return;}
 const unsigned n=a.GetCount()/width-5;
 ck(b.GetCount()==(n+(retain?5:0))*width);
 for(unsigned j=0;j<n+5;++j)for(unsigned d=0;d<width;++d){
  unsigned v=retain?j:(j<3?0:(j>=n+3?n-1:j-3));
  eq(a[j*width+d],b[v*width+d]);
 }
}
static void physical(old::bspline_motion const&a,compact::bspline_motion const&b) {
 for(unsigned y=0;y<3;++y){
  unsigned count=a.Knots[y].GetCount();ck(b.Knots[y].GetCount()==(count?count-2:0));
  for(unsigned j=0;j<count;++j)eq(a.Knots[y][j],b.Knots[y][j<count-2?j:count-3]);
 }
 owner(a.Positions,b.Positions,3,false);owner(a.Rotations,b.Rotations,4,true);owner(a.Scales,b.Scales,9,false);
}
static void exact_span(array<float>const&ak,array<float>const&bk,array<float>const&av,array<float>const&bv,unsigned w,unsigned degree,double t,bool retain) {
 if(!ak.GetCount())return;
 unsigned i=old::FindKnot(ak,t),j=compact::FindKnot(bk,t);ck(i==j);
 float k[6],v[36];const float*p=compact::CompactKnotSpan(bk,j,degree,k);
 const float*q=retain?&bv[j*w]:compact::CompactValueSpan(bv,j,w,degree,v);
 if(degree)for(int d=-int(degree);d<=int(degree)-1;++d){
  // Original degree d reads knot offsets -(d)..(d-1), including current.
  eq((&ak[i])[d],p[d]);++span_checks;
 }
 for(int d=-int(degree*w);d<int(w);++d){eq((&av[i*w])[d],q[d]);++span_checks;}
}
static void transform_eq(transform const&a,transform const&b){
 for(unsigned i=0;i<3;++i){eq(a.Position[i],b.Position[i]);++components;}
 for(unsigned i=0;i<4;++i){eq(a.Rotation[i],b.Rotation[i]);++components;}
 for(unsigned y=0;y<3;++y)for(unsigned i=0;i<3;++i){eq(a.Scale[y][i],b.Scale[y][i]);++components;}
}
static void one(unsigned seed,unsigned dp,unsigned dr,unsigned ds){
 old::bspline_motion a;compact::bspline_motion b;
 unsigned counts[3];uint32_t s=0x84c3e211u+seed*971u;
 // Includes all-empty, sparse, one-key and mixed nonempty channels,
 // and selected/shared independent knot rows.
 for(unsigned k=0;k<3;++k){counts[k]=(seed%5==0)?0:((seed+k)%7==0?1:(seed+3*k)%16+2); if((seed+2*k)%11==0)counts[k]=0;make_knots(a.Knots[k],b.Knots[k],counts[k],s);}
 a.PositionKnots=b.PositionKnots=seed%3;a.RotationKnots=b.RotationKnots=(seed/3)%3;a.ScaleKnots=b.ScaleKnots=(seed/9)%3;
 a.PositionDegree=b.PositionDegree=dp;a.RotationDegree=b.RotationDegree=dr;a.ScaleDegree=b.ScaleDegree=ds;
 make_values(a.Positions,b.Positions,counts[a.PositionKnots],3,false,s);
 make_values(a.Rotations,b.Rotations,counts[a.RotationKnots],4,true,s);
 make_values(a.Scales,b.Scales,counts[a.ScaleKnots],9,false,s);
 unsigned aw=a.Positions.GetCount()+a.Rotations.GetCount()+a.Scales.GetCount(),bw=b.Positions.GetCount()+b.Rotations.GetCount()+b.Scales.GetCount(),want=0;
 for(unsigned k=0;k<3;++k){aw+=a.Knots[k].GetCount();bw+=b.Knots[k].GetCount();if(counts[k])want+=2;}
 if(counts[a.PositionKnots])want+=15;if(counts[a.ScaleKnots])want+=45;
 ck(aw-bw==want);old_words+=aw;new_words+=bw;
 const float matrices[3][9]={{0,-1,0,1,0,0,0,0,1},{-1,0,0,0,1,0,0,0,1},{0.5f,0.25f,0,0,1.25f,0.125f,0,0,0.75f}};
 const float moves[3][3]={{0.125f,-0.75f,2},{-1,0.5f,0.25f},{0.375f,-0.625f,0.875f}};
 for(unsigned pass=0;pass<4;++pass){
  physical(a,b);eq(a.GetDuration(),b.GetDuration());
  double times[64];unsigned n=0;
  times[n++]=-1.0;times[n++]=0.0;
  for(unsigned y=0;y<3;++y)if(counts[y]){
   float first=a.Knots[y][3],last=a.Knots[y][counts[y]+2];
   times[n++]=first-0.125;times[n++]=first;times[n++]=last;times[n++]=last+0.125;
   for(unsigned j=1;j<counts[y];++j){ if(n+2>64)break; times[n++]=a.Knots[y][j+3];times[n++]=(double(a.Knots[y][j+2])+double(a.Knots[y][j+3]))*0.5;}
   if(n+20>64)break;
  }
  for(unsigned t=0;t<n;++t){
   exact_span(a.Knots[a.PositionKnots],b.Knots[b.PositionKnots],a.Positions,b.Positions,3,dp,times[t],false);
   exact_span(a.Knots[a.RotationKnots],b.Knots[b.RotationKnots],a.Rotations,b.Rotations,4,dr,times[t],true);
   exact_span(a.Knots[a.ScaleKnots],b.Knots[b.ScaleKnots],a.Scales,b.Scales,9,ds,times[t],false);
   transform x,y; x.Position[0]=y.Position[0]=-7.125f; x.Scale[1][0]=y.Scale[1][0]=1.5f;
   bool f=a.Sample(times[t],t&1,x),g=b.Sample(times[t],t&1,y);
   ck(f==g&&f==(counts[a.PositionKnots]||counts[a.RotationKnots]||counts[a.ScaleKnots]));
   transform_eq(x,y);++samples;
  }
  physical(a,b);
  if(pass<3){a.ChangeBasis(moves[pass],matrices[pass]);b.ChangeBasis(moves[pass],matrices[pass]);++basis;}
 }
 ++cases;
}
int main(){
 for(unsigned seed=0;seed<32;++seed)for(unsigned dp=0;dp<4;++dp)for(unsigned dr=0;dr<4;++dr)for(unsigned ds=0;ds<4;++ds)one(seed,dp,dr,ds);
 ck(cases==2048&&basis==6144&&components==16*samples&&old_words>=new_words);
 printf("PASS %llu checks %llu cases %llu samples %llu components %llu span checks %llu basis %llu old words %llu new words\n",(unsigned long long)checks,(unsigned long long)cases,(unsigned long long)samples,(unsigned long long)components,(unsigned long long)span_checks,(unsigned long long)basis,(unsigned long long)old_words,(unsigned long long)new_words);
}
'''
q=(r/'src/granny/quaternion.cpp').read_text()
fixture=pre+q+'\nnamespace old {\n'+cl+methods(old)+'\n}\n#define DUKEMP_XBOX 1\n#define DUKEMP_XBOX_GRANNY_SPLINE_COMPACT_ENDPOINTS 1\nnamespace compact {\n'+cl+methods(new)+'\n}\n'+h
# Optional second stage: logical rotation rows, independently verify the
# source sign-correction count and retained prefix equality.
if '--rotations' in sys.argv:
    rot=new
    for f,a,b in json.loads((r/'port/xbox_granny_spline_compact_rotations_overlay.json').read_text())['changes'][0]['edits']:
        assert f=='src/granny/bspline_motion.cpp' and rot.count(a)==1
        rot=rot.replace(a,b)
    assert hashlib.sha256(rot.encode()).hexdigest()=='ce9c1f78f7cca2fcd2c21313eb981c837a4dd066cd0b3991a799044119e0c6b3'
    def counted_methods(s,is_old):
        text=methods(s)
        a='\t\t\tNegate(&Rotations[Index]);\n'
        assert text.count(a)==1
        added='\t\t\tif (Index>=12 && Index<Rotations.GetCount()-8) ++logical_negations;\n' if is_old else '\t\t\t++logical_negations;\n'
        return 'static uint64_t logical_negations;\n'+text.replace(a,a+added)
    def one(a,b):
        global h
        assert h.count(a)==1,a
        h=h.replace(a,b)
    one('if(width==4&&d==3)v=1.0f+v*0.125f;',"""if(width==4) {
   // Four near-half-turn orientations, with dominant X/Y alternating so
   // matrix-to-quaternion canonicalization can cross the hemisphere.
   const float r[4][4]={{0.75f,-0.625f,0.0625f,0.03125f},{0.625f,-0.75f,-0.0625f,0.03125f},
       {-0.75f,0.625f,0.03125f,-0.0625f},{-0.625f,0.75f,-0.03125f,-0.0625f}};
   v=r[j%4][d];
  }""")
    one('if(d==0&&(j%3==0))','if(width!=4&&d==0&&(j%3==0))')
    one('owner(a.Positions,b.Positions,3,false);owner(a.Rotations,b.Rotations,4,true);owner(a.Scales,b.Scales,9,false);',"""owner(a.Positions,b.Positions,3,false);
 if(!a.Rotations.GetCount()){ck(!b.Rotations.GetCount()&&!a.Rotations.Begin()&&!b.Rotations.Begin());}
 else{
  const unsigned n=a.Rotations.GetCount()/4-5;ck(b.Rotations.GetCount()==n*4);
  // Every original prefix record equals the first logical owner exactly;
  // the two suffix records are intentionally not observed by Sample.
  for(unsigned j=0;j<n+3;++j)for(unsigned d=0;d<4;++d)
   eq(a.Rotations[j*4+d],b.Rotations[(j<3?0:j-3)*4+d]);
 }
 owner(a.Scales,b.Scales,9,false);""")
    one('counts[a.RotationKnots],4,true,s','counts[a.RotationKnots],4,false,s')
    one('a.Rotations,b.Rotations,4,dr,times[t],true','a.Rotations,b.Rotations,4,dr,times[t],false')
    one('if(counts[a.PositionKnots])want+=15;if(counts[a.ScaleKnots])want+=45;','if(counts[a.PositionKnots])want+=15;if(counts[a.RotationKnots])want+=20;if(counts[a.ScaleKnots])want+=45;')
    a='ck(cases==2048&&basis==6144&&components==16*samples&&old_words>=new_words);'
    one(a,a+'\n ck(old::logical_negations==compact::logical_negations&&old::logical_negations>0);\n printf("Exact original logical rotation sign flips %llu\\n",(unsigned long long)old::logical_negations);')
    fixture=pre+q+'\nnamespace old {\n'+cl+counted_methods(old,True)+'\n}\n#define DUKEMP_XBOX 1\n#define DUKEMP_XBOX_GRANNY_SPLINE_COMPACT_ENDPOINTS 1\n#define DUKEMP_XBOX_GRANNY_SPLINE_COMPACT_ROTATIONS 1\nnamespace compact {\n'+cl+counted_methods(rot,False)+'\n}\n'+h
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d);src=d/'fixture.cpp';src.write_text(fixture)
    for opt in ('-O0','-O2','-Os'):
        out=d/'fixture';subprocess.run([next((v for v in sys.argv[1:] if not v.startswith('--')),'clang++'),opt,'-std=gnu++98','-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(r/'src'),str(src),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
