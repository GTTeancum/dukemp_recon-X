"""Generate detached, synthetic actual-original/candidate projection owners."""
from pathlib import Path
import hashlib,json,subprocess,sys
here=Path(__file__).resolve().parent;port=here.parents[1];root=port.parent
out=Path(sys.argv[1]).resolve();out.mkdir(parents=True,exist_ok=True)
assert not (out/'src').exists();(out/'src').mkdir()
cache='xbox_projection_cache_overlay.json'
args=('xbox_runtime_overlay.json','xbox_texture_overlay.json','xbox_gl1_ui_overlay.json','xbox_true_widescreen_overlay.json',cache)
subprocess.run([sys.executable,'-I',str(port/'tools/overlay.py'),str(out/'overlay'),'--xbox-gl1',*[str(port/x) for x in args]],check=True,stdout=subprocess.DEVNULL)
def sha(d):return hashlib.sha256(d).hexdigest()
def extract(s,k):
    i=s.index(k);a=s.index(b'{',i);n=0
    for j in range(a,len(s)):
        if s[j]==123:n+=1
        if s[j]==125:
            n-=1
            if not n:return s[i:j+2]
    raise AssertionError(k)
c=(out/'overlay/files/src/prism3d/rend_projection.cpp').read_bytes();assert sha(c)=='5952c0e1f71977a9e637213328023518a6a2f0d98043455f8c28cd7c5d7f353f'
e=json.loads((port/cache).read_text())['changes'][0]['edits'];b=c
for _,old,new in e:
    assert b.count(new.encode())==1;b=b.replace(new.encode(),old.encode(),1)
assert sha(b)=='40f1315cb70feaf8c96b92d0cfee7289c1c407e5adbf9093c8ef18df4c2dc4c0'
H=e[0][2].removesuffix(e[0][1]).encode();v=extract((out/'overlay/files/src/prism3d/rend_viewport.cpp').read_bytes(),b'void rend_get_workspace(')
common=(here/'native_common.inc').read_bytes();owner=(here/'native_owner.inc').read_bytes()
for name,source,head,want in [('old',b,b'','32497a623ba6597fb54db1b5710958acbc0e4c0e48ffd9cf2294266b5cf20d65'),('new',c,H,'270c5f2cf8ff53dd3b3389f3af4d9609451904a40e12b81a036d4a8c376b5ee8')]:
    f=extract(source,b'void rend_get_proj_matrix(').replace(b'void rend_get_proj_matrix',b'extern "C" void DUKEMP_PROJECTION_NATIVE_CALC',1)
    data=common+owner+v+head+f
    assert sha(data)==want,(name,len(data),sha(data));(out/'src'/f'{name}.cpp').write_bytes(data)
m=common+(here/'native_main.inc').read_bytes();assert sha(m)=='bf7da05782eb8b5896d1a7a72f8009b059dc349bc03db3f547bd3c5552d0aa67';(out/'src/main.cpp').write_bytes(m)
