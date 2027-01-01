"""Detached actual stage2 source evaluator parity, scope and owner conservation."""
import hashlib,json,pathlib,subprocess,sys,tempfile
d=pathlib.Path(__file__).resolve().parent;r=d.parents[2]
srcdir=r/'src'
def one(s,a,b):
    assert s.count(a)==1,(s.count(a),a[:100])
    return s.replace(a,b)
def overlay(s,filename,name):
    j=json.loads((r/'port'/name).read_text())
    for c in j['changes']:
        for f,a,b,*n in c['edits']:
            if f==filename:
                assert s.count(a)==(n or [1])[0]
                s=s.replace(a,b)
    return s
f='src/granny/bspline_motion.cpp'
rot=(r/f).read_text()
for name in ('xbox_granny_spline_compact_endpoints_overlay.json','xbox_granny_spline_compact_rotations_overlay.json'):
    rot=overlay(rot,f,name)
share=overlay(rot,f,'xbox_granny_knot_share_overlay.json')
j=json.loads((r/'port/xbox_granny_knot_share_overlay.json').read_text())['changes'][0]['edits']
guard='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_KNOT_SHARE) && DUKEMP_XBOX_GRANNY_KNOT_SHARE\n'
head=next(b for f,a,b in j if f=='src/granny/motion.h' and a=='class bspline_motion : public motion')
header_block=head[len(guard):head.index('#else\ntypedef array<real32>')]
block=next(b for f,a,b in j if f=='src/granny/bspline_motion.cpp' and a=='#include "granny/vector_types.h"\n')
share_block=block[block.index(guard)+len(guard):block.rindex('#endif\n')]
assert hashlib.sha256(header_block.encode()).hexdigest()=='a5322b13a5d4bc14f19196bead7c455ab9bbaca1d4ae98ddf0c9849e1dd4630b'
assert hashlib.sha256(share_block.encode()).hexdigest()=='d74f1b301093ec059d775def82b436399b41dda561ef599e71e2f64f16142b1a'
pre=(d/'prefix.cpp').read_text();suffix=(d/'suffix.cpp').read_text()
cl='struct bspline_motion {\n\tarray<real32> Knots[3],Positions,Rotations,Scales;\n\tuint32 PositionDegree,RotationDegree,ScaleDegree,PositionKnots,RotationKnots,ScaleKnots;\n\treal32 GetDuration();\n\tbool Sample(real64,bool,transform&);\n\tvoid ChangeBasis(real32 const*,real32 const*);\n};\n'
cl2=cl.replace('array<real32> Knots[3],Positions,Rotations,Scales;','bspline_knot_row Knots[3];array<real32> Positions,Rotations,Scales;')
def methods(s):return s[s.index('real32 bspline_motion::GetDuration()'):s.index('bspline_motion::bspline_motion(uint32 Size, void const *Data)')]
q=(srcdir/'granny/quaternion.cpp').read_text()
fblock=one(share_block.replace('#include "port.h"\n',''),'static knot_shared_owner *kss_new_owner(){return new knot_shared_owner;}','static knot_shared_owner *kss_new_owner(){return aux_allow?new knot_shared_owner:0;}')
fixture=pre+q+'\nnamespace original {\n'+cl+methods(rot)+'\n}\nnamespace cas {\n'+header_block+cl2+'\n}\n'+fblock+'\nnamespace cas {\n'+methods(share)+'\n}\n'+suffix
assert len(fixture.encode())==49697 and hashlib.sha256(fixture.encode()).hexdigest()=='91907c5b1f0aefa7a3b97cab7b66d786325a72dba0035053d0325aa497f5f721'
compiler=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'clang++')
lli=compiler.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2','s'):
        p=pathlib.Path(tmp)/('fixture-'+opt+'.bc')
        subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(srcdir),'-emit-llvm','-c','-o',str(p),'-'],input=fixture,text=True,check=True)
        subprocess.run([str(lli),str(p)],check=True)
guard_fixture=pre+'\nnamespace cas {\n'+header_block+'\n}\n'+share_block.replace('#include "port.h"\n','')+(d/'guards.cpp').read_text()
assert len(guard_fixture.encode())==14130 and hashlib.sha256(guard_fixture.encode()).hexdigest()=='83bdd88708e1d612e5c320838aa45c2719cb2129d2d9bfaee845ca5ee188bb62'
with tempfile.TemporaryDirectory() as tmp:
    for case in (1,2,3,4):
        for opt in ('0','2','s'):
            p=pathlib.Path(tmp)/('guard-'+str(case)+'-'+opt+'.bc')
            subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-O'+opt,'-DCASE_KIND='+str(case),'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(srcdir),'-emit-llvm','-c','-o',str(p),'-'],input=guard_fixture,text=True,check=True)
            subprocess.run([str(lli),str(p)],check=True)
