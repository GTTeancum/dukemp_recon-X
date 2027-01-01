"""Actual dstring class and original owner methods, synthetic text and real malloc."""
import hashlib,json,pathlib,subprocess,sys,tempfile
d=pathlib.Path(__file__).resolve().parent;r=d.parents[2]
def overlay(f,names):
 s=(r/f).read_text()
 for name in names:
  for c in json.loads((r/'port'/name).read_text())['changes']:
   for ff,a,b,*n in c.get('edits',[]):
    if f==ff:
     assert s.count(a)==(n or [1])[0]
     s=s.replace(a,b)
 return s
h=overlay('src/include/p3/p3_containers.h',['overlay.json'])
s=overlay('src/p3shared/dstring.cpp',['overlay.json','xbox_dstring_owner_measure_overlay.json'])
cl=h[h.index('class dstring_t {'):h.index('\nclass font_data_t {')]
guard='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_DSTRING_OWNER_MEASURE) && DUKEMP_XBOX_DSTRING_OWNER_MEASURE\n'
s=s[s.index(guard):].replace('#include "port.h"\n','')
fixture=(d/'prefix.cpp').read_text()+cl+s+(d/'suffix.cpp').read_text()
assert len(fixture.encode())==17245 and hashlib.sha256(fixture.encode()).hexdigest()=='667a882d3ecf870f91821c41a0339fb2e1ddd8799936122f6fb121d032192399'
cc=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'clang++');lli=cc.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
 for opt in ('0','2','s'):
  p=pathlib.Path(tmp)/'fixture.bc'
  subprocess.run([str(cc),'-x','c++','-std=gnu++98','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-emit-llvm','-c','-o',str(p),'-'],input=fixture,text=True,check=True)
  subprocess.run([str(lli),str(p)],check=True)
