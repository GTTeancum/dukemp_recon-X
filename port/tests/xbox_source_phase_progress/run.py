"""Detached actual original server handler and positive shared phase sample oracle."""
from pathlib import Path
import hashlib,json,subprocess,sys,tempfile
d=Path(__file__).resolve().parent;r=d.parents[2];name='src/prism3d/server.cpp'
def apply(s,p):
    for c in json.loads((r/'port'/p).read_text())['changes']:
        for f,a,b,*n in c.get('edits',[]):
            if f==name:
                assert s.count(a)==(n or [1])[0],(f,a)
                s=s.replace(a,b)
    return s
base=apply((r/name).read_text(),'overlay.json')
assert hashlib.sha256(base.encode()).hexdigest()=='56474c1267111f0e8b8e461eb9a40a370d31482dcca3f8e80049bb500f92d268'
new=apply(base,'xbox_source_phase_progress_overlay.json')
assert hashlib.sha256(new.encode()).hexdigest()=='fbd29005f39626e98caaacd62a65187bdbcd02c929db00351e7d9ecb33bb2420'
header=(r/'port/include/xbox_source_phase_progress.h').read_text()
assert hashlib.sha256(header.encode()).hexdigest()=='5f7c4aa13d633a3c5cb3a2878e75672e4d3eeec574c6d9c69eafc48f4b21f201'
i=new.index('void server_t::handler()');j=new.index('void server_t::run_physics()',i)
fixture=(d/'prefix.cpp').read_text()+header+(d/'stub.cpp').read_text()+new[i:j]+(d/'suffix.cpp').read_text()
assert len(fixture.encode())==14237 and hashlib.sha256(fixture.encode()).hexdigest()=='2f2c93b7b3cb834a8fbd34a8fb5cb746d6fe6011bf8170d5ddab566082868e8c',(len(fixture.encode()),hashlib.sha256(fixture.encode()).hexdigest())
compiler=Path(sys.argv[1] if len(sys.argv)>1 else 'clang++');lli=compiler.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2','s'):
        for arm in (0,1):
            p=Path(tmp)/f'fixture-{opt}-{arm}.bc'
            subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(r/'port/platform'),'-DDUKEMP_XBOX=1',f'-DDUKEMP_XBOX_SERVER_HANDLER_PHASE_MEASURE={arm}','-emit-llvm','-c','-o',str(p),'-'],input=fixture,text=True,check=True)
            subprocess.run([str(lli),str(p)],check=True)
