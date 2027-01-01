"""Actual original Notify and typed owned array numeric metadata fixture."""
import pathlib,hashlib,json,subprocess,sys,tempfile
d=pathlib.Path(__file__).resolve().parent;r=d.parents[2];srcdir=r/'src'
edits=json.loads((r/'port/xbox_granny_inactive_binding_measure_overlay.json').read_text())['changes'][0]['edits']
guard='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_INACTIVE_BINDING_MEASURE) && DUKEMP_XBOX_GRANNY_INACTIVE_BINDING_MEASURE\n'
def subsection(s):
 return s[s.index(guard)+len(guard):s.rindex('#endif\n')]
method=subsection(next(b for f,a,b in edits if f.endswith('/bone_binding.cpp')))
observer=subsection(next(b for f,a,b in edits if f.endswith('/rst_affector.cpp') and a=='#include "granny/rst_affector.h"\n'))
rn=(srcdir/'granny/rst_affector.cpp').read_text()
for f,a,b in edits:
 if f.endswith('/rst_affector.cpp'):
  assert rn.count(a)==1
  rn=rn.replace(a,b)
notify=rn[rn.index('void rst_affector::Notify('):rn.index('rst_affector::rst_affector(')]
fixture=(d/'prefix.cpp').read_text()+method.replace('#include "port.h"\n','')+observer+(d/'stub.cpp').read_text()+notify+(d/'suffix.cpp').read_text()
assert len(fixture.encode())==8945 and hashlib.sha256(fixture.encode()).hexdigest()=='a6ec93e9244f7ee5e26b9e50329f2ef9758648f3216b4240ec8bfbdb5f8332e5'
compiler=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'clang++');lli=compiler.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
 for opt in ('0','2','s'):
  p=pathlib.Path(tmp)/('fixture-'+opt+'.bc')
  subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(srcdir),'-emit-llvm','-c','-o',str(p),'-'],input=fixture,text=True,check=True)
  subprocess.run([str(lli),str(p)],check=True)
