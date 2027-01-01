"""Exact original ordered distance predicate host numeric parity."""
from pathlib import Path
import hashlib,json,subprocess,sys,tempfile
here=Path(__file__).resolve().parent;root=here.parents[2];port=root/'port'
cache='xbox_frustum_dist_reuse_overlay.json'
def sha(d):return hashlib.sha256(d).hexdigest()
def extract(s,k):
    i=s.index(k);a=s.index(b'{',i);n=0
    for j in range(a,len(s)):
        if s[j]==123:n+=1
        elif s[j]==125:
            n-=1
            if not n:return s[i:j+2]
    raise AssertionError(k)
with tempfile.TemporaryDirectory() as d:
    p=Path(d);out=p/'overlay';names=('xbox_runtime_overlay.json','xbox_texture_overlay.json','xbox_gl1_ui_overlay.json',cache)
    subprocess.run([sys.executable,'-I',str(port/'tools/overlay.py'),str(out),'--xbox-gl1',*[str(port/x) for x in names]],check=True,stdout=subprocess.DEVNULL)
    c=(out/'files/src/prism3d/rend_projection.cpp').read_bytes();assert len(c)==7903 and sha(c)=='72fd1813b0a13437431ac1e375949f3ec125e0e122ddc634a19fe4403f9546e4'
    _,old,new=json.loads((port/cache).read_text())['changes'][0]['edits'][0];assert c.count(new.encode())==1
    b=c.replace(new.encode(),old.encode(),1);assert len(b)==6819 and sha(b)=='40f1315cb70feaf8c96b92d0cfee7289c1c407e5adbf9093c8ef18df4c2dc4c0'
    q=(port/'tests/xbox_frustum_dp_prefix.inc').read_bytes()+b'#include <stdlib.h>\n#define P3_EXPORT\n';sp=extract(b,b'\nuchar_or_bool rend_sphere_visible(const vec3_t &pos, float radius)\n{')
    a=extract(b,b'P3_EXPORT uchar_or_bool rend_sphere_visible_dist(').replace(b'P3_EXPORT uchar_or_bool rend_sphere_visible_dist',b'__attribute__((noinline)) uchar_or_bool old_distance')
    n=extract(c,b'P3_EXPORT uchar_or_bool rend_sphere_visible_dist(').replace(b'P3_EXPORT uchar_or_bool rend_sphere_visible_dist',b'__attribute__((noinline)) uchar_or_bool new_distance')
    source=q+sp+a+n+(here/'suffix.cpp').read_bytes();assert len(source)==9845 and sha(source)=='6958321e96f2e45eb3b31d43329b19ab3f625e4999734d20ffb6ef1d50054ed7'
    f=p/'fixture.cpp';f.write_bytes(source);cc=sys.argv[1] if len(sys.argv)>1 else 'clang++'
    for mode,flags in [('default',[]),('strict',['-frounding-math','-ffp-exception-behavior=strict'])]:
        for opt in ('0','2','s'):
            for arm in ('0','1'):
                exe=p/f'{mode}-{opt}-{arm}'
                subprocess.run([cc,'-std=gnu++98','-fms-extensions','-fno-builtin','-ffp-contract=off','-Wall','-Wextra','-Werror','-Wno-sign-compare','-isystem',str(root/'src/include'),'-O'+opt,'-DDUKEMP_XBOX=1','-DDUKEMP_XBOX_FRUSTUM_DP=1','-DDUKEMP_XBOX_FRUSTUM_DIST_REUSE='+arm,*flags,str(f),'-lm','-o',str(exe)],check=True)
                subprocess.run([str(exe)],check=True)
