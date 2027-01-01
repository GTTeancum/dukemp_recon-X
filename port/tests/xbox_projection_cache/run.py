"""Reproduce exact original projection memo host parity with strict FP semantics."""
from pathlib import Path
import hashlib,json,subprocess,sys,tempfile
here=Path(__file__).resolve().parent;root=here.parents[2];port=root/'port'
cache='xbox_projection_cache_overlay.json'
def sha(data):return hashlib.sha256(data).hexdigest()
def extract(s,k):
    i=s.index(k);a=s.index(b'{',i);n=0
    for j in range(a,len(s)):
        if s[j]==123:n+=1
        if s[j]==125:
            n-=1
            if not n:return s[i:j+2]
    raise AssertionError(k)
with tempfile.TemporaryDirectory() as d:
    p=Path(d);out=p/'overlay'
    overlays=('xbox_runtime_overlay.json','xbox_texture_overlay.json','xbox_gl1_ui_overlay.json','xbox_true_widescreen_overlay.json',cache)
    subprocess.run([sys.executable,'-I',str(port/'tools/overlay.py'),str(out),'--xbox-gl1',*[str(port/x) for x in overlays]],check=True,stdout=subprocess.DEVNULL)
    candidate=(out/'files/src/prism3d/rend_projection.cpp').read_bytes()
    assert len(candidate)==10810 and sha(candidate)=='5952c0e1f71977a9e637213328023518a6a2f0d98043455f8c28cd7c5d7f353f'
    edits=json.loads((port/cache).read_text())['changes'][0]['edits'];base=candidate
    for _,old,new in edits:
        assert base.count(new.encode())==1
        base=base.replace(new.encode(),old.encode(),1)
    assert len(base)==6819 and sha(base)=='40f1315cb70feaf8c96b92d0cfee7289c1c407e5adbf9093c8ef18df4c2dc4c0'
    H=edits[0][2].removesuffix(edits[0][1]).encode()
    viewport=(out/'files/src/prism3d/rend_viewport.cpp').read_bytes()
    vp=extract(viewport,b'void rend_get_workspace(').replace(b'\t*r = workspace;',b'    ++workspace_calls;\n\t*r = workspace;',1)
    a=extract(base,b'void rend_get_proj_matrix(').replace(b'void rend_get_proj_matrix',b'__attribute__((noinline)) void baseline_projection',1)
    b=extract(candidate,b'void rend_get_proj_matrix(').replace(b'void rend_get_proj_matrix',b'__attribute__((noinline)) void candidate_projection',1)
    source=(here/'prefix.cpp').read_bytes()+vp+b'\n#define tan baseline_tan\n'+a+b'#undef tan\n'+H+b'#define tan candidate_tan\n'+b+b'#undef tan\n'+(here/'suffix.cpp').read_bytes()
    assert len(source)==12969 and sha(source)=='b1a92534942c384247d7d731d7691a2cf7fae65261260833ad394f2e7ab64189'
    f=p/'fixture.cpp';f.write_bytes(source)
    c=sys.argv[1] if len(sys.argv)>1 else 'clang++'
    for opt in ('0','2','s'):
        for arm in ('0','1'):
            exe=p/f'fixture-{opt}-{arm}'
            subprocess.run([c,'-std=gnu++98','-fno-builtin','-ffp-contract=off','-frounding-math','-ffp-exception-behavior=strict','-O'+opt,'-DDUKEMP_XBOX=1','-DDUKEMP_XBOX_TRUE_WIDESCREEN=1','-DDUKEMP_XBOX_PROJECTION_CACHE='+arm,str(f),'-lm','-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
