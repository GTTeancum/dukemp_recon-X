"""Detached exact original typed allocation observer, positive owner shapes only."""
import hashlib,json,pathlib,subprocess,sys,tempfile
d=pathlib.Path(__file__).resolve().parent;r=d.parents[2]
pre0=(r/'port/tests/xbox_granny_model_owner_measure/run.py').read_text()
i=pre0.index("pre=r'''")+len("pre=r'''");j=pre0.index("'''",i);pre=pre0[i:j]
def one(s,a,b):
    assert s.count(a)==1,(s.count(a),a)
    return s.replace(a,b,1)
pre=one(pre,'#include "granny/array.h"\n','#include "granny/array.h"\n#include "granny/transform.h"\n#include "granny/weight_word.h"\n')
pre=one(pre,'struct mesh_bone { unsigned char value[124]; };','struct mesh_point:public vector3 {mesh_point(zero_tag const&Tag=Zero):vector3(Tag){}};\nstruct mesh_bone {unsigned char value[112];array<weight_word> Weights;};')
pre=one(pre,'struct mesh {growing_array<mesh_bone> Bones;growing_array<array<uint16> > Triangles;};','struct mesh {growing_array<mesh_bone> Bones;growing_array<array<uint16> > Triangles;array<mesh_point> Points,Normals,vertex_colors;array<weight_word> Weights;array<uint32> Copies;};')
original=json.loads((r/'port/xbox_granny_model_owner_measure_overlay.json').read_text())['changes'][0]['edits'][0][2]
old=original[original.index('#include <stdint.h>'):original.rindex('#endif\n')].replace('#include "port.h"\n','')
a,b=json.loads((r/'port/xbox_granny_model_fixed_measure_overlay.json').read_text())['changes'][0]['edits'][0][1:]
guard='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_MODEL_FIXED_MEASURE) && DUKEMP_XBOX_GRANNY_MODEL_FIXED_MEASURE\n'
assert b.startswith(a+guard) and b.endswith('#endif\n')
fixed=b[len(a+guard):-len('#endif\n')]
assert hashlib.sha256(fixed.encode()).hexdigest()=='df744699afd77b1ea0c818c0f28f88ee99499209ece7f0746f5006c39670c260'
fixture=pre+old+fixed+(d/'suffix.cpp').read_text()
assert len(fixture.encode())==15022 and hashlib.sha256(fixture.encode()).hexdigest()=='0ef0e261c712ec5d6d2b3799644a34d3501c198b3f4275cfa7e8fa77708ae822',(len(fixture.encode()),hashlib.sha256(fixture.encode()).hexdigest())
compiler=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'clang++')
lli=compiler.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2','s'):
        p=pathlib.Path(tmp)/('fixture-'+opt+'.bc')
        subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(r/'src'),'-I'+str(r/'port/include'),'-emit-llvm','-c','-o',str(p),'-'],input=fixture,text=True,check=True)
        subprocess.run([str(lli),str(p)],check=True)
