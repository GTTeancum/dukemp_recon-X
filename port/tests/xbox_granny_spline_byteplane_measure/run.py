"""Detached exact original ChangeBasis with passive typed-owner projection."""
import hashlib,json,pathlib,subprocess,sys,tempfile
d=pathlib.Path(__file__).resolve().parent;r=d.parents[2]
filename='src/granny/bspline_motion.cpp'
def apply(s,name):
    data=json.loads((r/'port'/name).read_text())
    for c in data['changes']:
        for f,a,b,*n in c['edits']:
            if f==filename:
                assert s.count(a)==(n or [1])[0]
                s=s.replace(a,b)
    return s
share=(r/filename).read_text()
for n in ('xbox_granny_spline_compact_endpoints_overlay.json','xbox_granny_spline_compact_rotations_overlay.json','xbox_granny_knot_share_overlay.json'):
    share=apply(share,n)
name='xbox_granny_spline_byteplane_measure_overlay.json'
new=apply(share,name)
edits=json.loads((r/'port'/name).read_text())['changes'][0]['edits']
guard='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_SPLINE_BYTEPLANE_MEASURE) && DUKEMP_XBOX_GRANNY_SPLINE_BYTEPLANE_MEASURE\n'
def extract(e):
    a,b=e[1:];assert b.startswith(a+guard) and b.endswith('#endif\n')
    return b[len(a+guard):-len('#endif\n')]
block=extract(edits[0]);ctor=extract(edits[3]);dtor=extract(edits[4])
assert hashlib.sha256(block.encode()).hexdigest()=='bde49d6e03d6bcfe33362136308565e8d07c328cba77663138d1d8eacfa5f587'
pre=(r/'port/tests/xbox_granny_knot_share/prefix.cpp').read_text();q=(r/'src/granny/quaternion.cpp').read_text()
cls='struct bspline_motion { array<real32> Positions,Rotations,Scales; void ChangeBasis(real32 const*,real32 const*); };\n'
cls2='struct bspline_motion { array<real32> Positions,Rotations,Scales; void ChangeBasis(real32 const*,real32 const*); void ConstructDone(); ~bspline_motion(); };\n'
basis=lambda s:s[s.index('inline void Negate('):s.index('bspline_motion::bspline_motion(uint32 Size, void const *Data)')]
sourcector='void bspline_motion::ConstructDone(){\n'+ctor+'}\n'
sourcedtor='bspline_motion::~bspline_motion(){\n'+dtor+'}\n'
f=pre+'#define DUKEMP_XBOX_GRANNY_SPLINE_BYTEPLANE_MEASURE 1\nstatic void eq(real32 a,real32 b){uint32_t x,y;memcpy(&x,&a,4);memcpy(&y,&b,4);ck(x==y);}\n'+q+'\n'+block.replace('#include "port.h"\n','')+'\nnamespace oracle_base {\n'+cls+basis(share)+'\n}\nnamespace cas {\n'+cls2+basis(new)+sourcector+sourcedtor+'\n}\n'+(d/'suffix.cpp').read_text()
assert len(f.encode())==23423 and hashlib.sha256(f.encode()).hexdigest()=='9328c62b612c93b1d8a1055c8a66f51f463c7dad2fad00a47ac5101ee3325aff',(len(f.encode()),hashlib.sha256(f.encode()).hexdigest())
compiler=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'clang++')
lli=compiler.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2','s'):
        p=pathlib.Path(tmp)/('fixture-'+opt+'.bc')
        subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(r/'src'),'-emit-llvm','-c','-o',str(p),'-'],input=f,text=True,check=True)
        subprocess.run([str(lli),str(p)],check=True)
