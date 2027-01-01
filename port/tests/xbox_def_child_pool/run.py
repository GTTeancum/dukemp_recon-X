"""Original constructor, destructor and child getter against synthetic typed owner."""
from pathlib import Path
import hashlib,json,subprocess,sys,tempfile
d=Path(__file__).resolve().parent;r=d.parents[2];name='src/p3shared/def_obj.cpp'
src=(r/name).read_text()
guard='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_DEF_CHILD_POOL_MEASURE) && DUKEMP_XBOX_DEF_CHILD_POOL_MEASURE\n'
for c in json.loads((r/'port/xbox_def_child_pool_measure_overlay.json').read_text())['changes']:
    for f,a,b in c['edits']:
        assert name==f and src.count(a)==1
        src=src.replace(a,b)
assert hashlib.sha256(src.encode()).hexdigest()=='a5ce1dc16e9365cd5f5a21cc4dd8b4aa3089292ce0b7f74419a5f37b3c462260'
i=src.index(guard)+len(guard);j=src.index('#endif\n',i);block=src[i:j]
assert len(block)==4223 and hashlib.sha256(block.encode()).hexdigest()=='2b64fc7d8380190888f27cec48710afc79b34ceeb9570c4d3400c50fecaa9ce3'
ctor=src[src.index('def_obj_t::def_obj_t('):src.index('void def_obj_t::init_mm_only(')]
a=src.index('def_pool_t *def_obj_t::get_children()');z=src.index('\n}',a)+3;getter=src[a:z]
fixture=(d/'prefix.cpp').read_text()+block.replace('#include "port.h"\n','')+ctor+getter+'\n'+(d/'suffix.cpp').read_text()
assert len(fixture)==9500 and hashlib.sha256(fixture.encode()).hexdigest()=='12fb6cf2674e845d8851e188373a37859b5eb47b84781e7856bde6749f3031ac',(len(fixture),hashlib.sha256(fixture.encode()).hexdigest())
cc=Path(sys.argv[1] if len(sys.argv)>1 else 'clang++');lli=cc.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2','s'):
        p=Path(tmp)/f'fixture-{opt}.bc'
        subprocess.run([str(cc),'-x','c++','-std=gnu++98','-O'+opt,'-ffp-contract=off','-fno-fast-math','-fno-strict-aliasing','-fwrapv','-emit-llvm','-c','-o',str(p),'-'],input=fixture,text=True,check=True)
        subprocess.run([str(lli),str(p)],check=True)
