"""Exact original request-only observer fixture; no game assets or guest state."""
from pathlib import Path
import hashlib,json,subprocess,sys,tempfile
here=Path(__file__).resolve().parent;root=here.parents[2];port=root/'port'
overlay='xbox_map_load_owner_measure_overlay.json'
def sha(d):return hashlib.sha256(d).hexdigest()
with tempfile.TemporaryDirectory() as d:
    p=Path(d);out=p/'overlay';names=('xbox_runtime_overlay.json','xbox_texture_overlay.json','xbox_gl1_ui_overlay.json',overlay)
    subprocess.run([sys.executable,'-I',str(port/'tools/overlay.py'),str(out),'--xbox-gl1',*[str(port/n) for n in names]],check=True,stdout=subprocess.DEVNULL)
    cand=(out/'files/src/duke_base/map_resources.cpp').read_bytes()
    assert len(cand)==31806 and sha(cand)=='6b86324cf0bfec35ff01dcd417d5db50e8b34ef0c9c3658922f3a1417b7bc22a'
    edits=json.loads((port/overlay).read_text())['changes'][0]['edits'];base=cand
    for _,old,new in reversed(edits):
        assert base.count(new.encode())==1;base=base.replace(new.encode(),old.encode(),1)
    assert len(base)==21687 and sha(base)=='00f93577ca5e85ef79156cf75d892d463d0347da1f6c8fc2de21a876c2a4d69d'
    block=edits[0][2].removesuffix('\n'+edits[0][1]).encode()
    assert len(block)==6693 and sha(block)=='48ec71c5eefa1caa1def37a23522cf3e34296354cda911e4684b6a01e87432fe'
    source=(here/'prefix.cpp').read_bytes()+block+(here/'suffix.cpp').read_bytes()
    assert len(source)==11897 and sha(source)=='52d5d41f97a4e8bf9c9ccc509d73e94497bff077102dfa2b230fba48f40b534e'
    f=p/'fixture.cpp';f.write_bytes(source);c=sys.argv[1] if len(sys.argv)>1 else 'clang++'
    for opt in ('0','2','s'):
        exe=p/f'test-{opt}'
        subprocess.run([c,'-std=gnu++98','-fno-builtin','-Wall','-Wextra','-Werror','-Wno-missing-field-initializers','-O'+opt,'-DDUKEMP_XBOX=1','-DDUKEMP_XBOX_MAP_LOAD_OWNER_MEASURE=1',str(f),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
