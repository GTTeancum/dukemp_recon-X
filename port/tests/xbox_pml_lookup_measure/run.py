"""Exact generated PML source, synthetic valid FIFO resource lifetimes."""
import hashlib,json,os,pathlib,subprocess,sys,tempfile
d=pathlib.Path(__file__).resolve().parent;r=d.parents[2]
f='src/prism3d/pml.cpp'
s=(r/f).read_text()
for name in ('overlay.json','xbox_pml_lookup_measure_overlay.json'):
 for c in json.loads((r/'port'/name).read_text())['changes']:
  for ff,a,b,*n in c.get('edits',[]):
   if ff==f:
    assert s.count(a)==(n or [1])[0]
    s=s.replace(a,b)
b=s.encode();source=b[b.index(b'void pml_init()\n{'):b.index(b'// Moves the items of the finished line')]
assert len(source)==3007 and hashlib.sha256(source).hexdigest()=='57b726a32bfd1ffd18a00d516de3213349afc243bd2a90a7338231e557cf7ba2'
full=(d/'prefix.cpp').read_bytes()+(r/'port/include/xbox_pml_lookup_measure.inc').read_bytes()+source+(d/'suffix.cpp').read_bytes()
assert len(full)==16963 and hashlib.sha256(full).hexdigest()=='9683271f2cad657e2acf1e4757c883901cc47bff1974a76bf57f1be399bf8aae'
cc=sys.argv[1] if len(sys.argv)>1 else 'clang++'
with tempfile.TemporaryDirectory() as tmp:
 for mode in (0,1):
  for opt in ('0','2'):
   obj=pathlib.Path(tmp)/'fixture.o';exe=pathlib.Path(tmp)/'fixture'
   subprocess.run([cc,'-O'+opt,'-std=c++17','-DDUKEMP_XBOX_PML_LOOKUP_MEASURE='+str(mode),'-fsanitize=address,undefined','-fsanitize-trap=undefined','-x','c++','-c','-','-o',str(obj)],input=full,check=True)
   subprocess.run([cc,'-fsanitize=address',str(obj),'-o',str(exe)],check=True)
   subprocess.run([str(exe)],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
