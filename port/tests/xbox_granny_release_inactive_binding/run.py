"""Original animation-affector gate and ordinary private array ownership parity."""
import pathlib,hashlib,json,subprocess,sys,tempfile
d=pathlib.Path(__file__).resolve().parent;r=d.parents[2];srcdir=r/'src'
edits=json.loads((r/'port/xbox_granny_release_inactive_binding_overlay.json').read_text())['changes'][0]['edits']
guard='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_RELEASE_INACTIVE_BINDING) && DUKEMP_XBOX_GRANNY_RELEASE_INACTIVE_BINDING\n'
b=next(b for f,a,b in edits if f.endswith('/bone_binding.cpp'))
M=b[b.index(guard)+len(guard):b.rindex('#endif\n')]
assert len(M.encode())==187 and hashlib.sha256(M.encode()).hexdigest()=='0c4b0a2f999975babed0c03ce052453494dcad1972465dcf6de3a16f6d156a98'
s=(srcdir/'granny/rst_affector.cpp').read_text()
duration=s[s.index('real64 rst_affector::GetDuration('):s.index('// The number')]
for f,a,b in edits:
 if f.endswith('/rst_affector.cpp'):
  assert s.count(a)==1;s=s.replace(a,b)
notify=s[s.index('void rst_affector::Notify('):s.index('rst_affector::rst_affector(')]
fixture=(d/'prefix.cpp').read_text()+(srcdir/'granny/animation_affector.cpp').read_text()+M+(d/'stub.cpp').read_text()+duration+notify+(d/'suffix.cpp').read_text()
assert len(fixture.encode())==10881 and hashlib.sha256(fixture.encode()).hexdigest()=='dfe9763cc6d9e751f93aecbe8df49de08ab27cc5f0a4fafeb3adb9c348a34db2',(len(fixture.encode()),hashlib.sha256(fixture.encode()).hexdigest())
cc=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'clang++');lli=cc.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
 for mode in (0,1):
  for opt in ('0','2','s'):
   p=pathlib.Path(tmp)/'fixture.bc'
   subprocess.run([str(cc),'-x','c++','-std=gnu++98','-O'+opt,'-DDUKEMP_XBOX_GRANNY_RELEASE_INACTIVE_BINDING='+str(mode),'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(srcdir),'-emit-llvm','-c','-o',str(p),'-'],input=fixture,text=True,check=True)
   subprocess.run([str(lli),str(p)],check=True)
