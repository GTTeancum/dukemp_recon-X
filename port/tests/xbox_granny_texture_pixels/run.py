"""Ordinary original texture object and array owner edges; synthetic arrays, no media."""
from pathlib import Path
import hashlib,json,subprocess,sys,tempfile
d=Path(__file__).resolve().parent;r=d.parents[2];name='src/granny/texture.cpp'
src=(r/name).read_text()
for c in json.loads((r/'port/xbox_granny_texture_pixels_overlay.json').read_text())['changes']:
    for f,a,b in c['edits']:
        assert f==name and src.count(a)==1;src=src.replace(a,b)
assert len(src)==6738 and hashlib.sha256(src.encode()).hexdigest()=='c5ae2e089db9f069d472c5910a813e48c682158e5441b0a964c2e1210f836f98'
for a in ('#include "granny/texture.h"\n','#include "port.h"\n'):
    assert src.count(a)==1;src=src.replace(a,'')
fixture=(d/'prefix.cpp').read_text()+src+(d/'suffix.cpp').read_text()
assert len(fixture)==11303 and hashlib.sha256(fixture.encode()).hexdigest()=='2e9f9096aa649c5c78031bba7723818a0d370ff946c3e7dc4c6f3a9811c3e279',(len(fixture),hashlib.sha256(fixture.encode()).hexdigest())
cc=Path(sys.argv[1] if len(sys.argv)>1 else 'clang++');lli=cc.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2','s'):
        for arm in (0,1):
            p=Path(tmp)/f'fixture-{opt}-{arm}.bc'
            subprocess.run([str(cc),'-x','c++','-std=gnu++98','-O'+opt,'-DDUKEMP_XBOX=1',f'-DDUKEMP_XBOX_GRANNY_TEXTURE_PIXELS_MEASURE={arm}','-emit-llvm','-c','-o',str(p),'-'],input=fixture,text=True,check=True)
            subprocess.run([str(lli),str(p)],check=True)
