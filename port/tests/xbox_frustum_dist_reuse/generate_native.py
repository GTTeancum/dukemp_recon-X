"""Detached finite original/candidate ordered distance math owners."""
from pathlib import Path
import hashlib,json,subprocess,sys,shutil
here=Path(__file__).resolve().parent;port=here.parents[1];out=Path(sys.argv[1]).resolve();(out/'src').mkdir(parents=True)
names=('xbox_runtime_overlay.json','xbox_texture_overlay.json','xbox_gl1_ui_overlay.json','xbox_frustum_dist_reuse_overlay.json')
subprocess.run([sys.executable,'-I',str(port/'tools/overlay.py'),str(out/'overlay'),'--xbox-gl1',*[str(port/x) for x in names]],check=True,stdout=subprocess.DEVNULL)
def sha(d):return hashlib.sha256(d).hexdigest()
def extract(s,k):
 i=s.index(k);a=s.index(b'{',i);n=0
 for j in range(a,len(s)):
  if s[j]==123:n+=1
  elif s[j]==125:
   n-=1
   if n==0:return s[i:j+2]
 raise AssertionError(k)
c=(out/'overlay/files/src/prism3d/rend_projection.cpp').read_bytes();assert sha(c)=='72fd1813b0a13437431ac1e375949f3ec125e0e122ddc634a19fe4403f9546e4'
_,old,new=json.loads((port/names[-1]).read_text())['changes'][0]['edits'][0];b=c.replace(new.encode(),old.encode(),1);assert sha(b)=='40f1315cb70feaf8c96b92d0cfee7289c1c407e5adbf9093c8ef18df4c2dc4c0'
pre=(here/'native_prefix.inc').read_bytes();suf=(here/'native_suffix.inc').read_bytes();sp=extract(b,b'\nuchar_or_bool rend_sphere_visible(const vec3_t &pos, float radius)\n{')
for name,x,h in [('old',b,'dfc57f826ac2677caa6a3a37ea81b890f25d6d73af6ac3bf018ca9c6ae8b1ac8'),('new',c,'ff4870f149fe44e9484bb9744ba06f4f097a0f2d56698fdcc870dbc85f5e8309')]:
 data=pre+sp+extract(x,b'P3_EXPORT uchar_or_bool rend_sphere_visible_dist(')+suf;assert sha(data)==h,(name,len(data),sha(data));(out/'src'/f'{name}.cpp').write_bytes(data)
shutil.copy2(here/'native_main.cpp',out/'src/main.cpp');assert sha((out/'src/main.cpp').read_bytes())=='ca76fff33871a4e71960f46f7801e0e2a63ebfcc9407a061133521d7523c1cc3'
shutil.copy2(port/'tests/xbox_frustum_native/fixture_vectors.h',out/'src/fixture_vectors.h')
