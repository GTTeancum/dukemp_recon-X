"""Detached numeric checks of the exact optional original-source geometry seams.
No game data, graphics API, emulator or platform timing claim.
"""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parents[3]
compiler=sys.argv[1] if len(sys.argv)>1 else "clang++"
edits=json.loads((root/"port/xbox_true_widescreen_overlay.json").read_text())["changes"][0]["edits"]
def read(f): return (root/f).read_bytes().decode("latin1").replace("\r\n","\n")
def patched(f):
    text=read(f)
    for name,old,new in edits:
        if name==f:
            assert text.count(old)==1, (f,old)
            text=text.replace(old,new,1)
    return text
window=read("port/platform/xbox_window.cpp")
window=window[window.index("void port_edges("):window.index("// The target original graphics menu")]
bitmap=read("port/include/wide_bitmap.h").replace('#include "port.h"\n',"")
viewport=patched("src/prism3d/rend_viewport.cpp").replace('#include "prism3d/rend.h"\n',"")
ui=patched("src/include/game/ui_draw.h")
ui=ui[ui.index("inline void ui_set_pml_ref("):ui.rindex("#endif")]
ortho=next(new for name,old,new in edits if name=="src/gl/gl.cpp")
prefix=r'''
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
static unsigned checks;
static void ck(bool ok){++checks;if(!ok){std::fprintf(stderr,"HOLD %u\n",checks);std::abort();}}
static bool near(float a,float b){return std::fabs(a-b)<0.002f;}
static int view_width,view_height;
static float port_widescreen,port_widescreen_try=-1.f;
struct rect_t {
  float l,r,t,b;
  rect_t():l(0),r(0),t(0),b(0){}
  rect_t(float ll,float rr,float tt,float bb):l(ll),r(rr),t(tt),b(bb){}
};
struct c_item_t {unsigned short flags;char name[64];};
static void rend_viewport_changed();
static void rend_frustum_changed(){}
static void rend_projection_changed(){}
struct ui_view_e {bool dynamic_csystem;rect_t csystem;};
static float pml_w,pml_h;
static void pml_set_ref(float w,float h){pml_w=w;pml_h=h;}
static void rend_get_params(int*w,int*h,int*b){*w=view_width;*h=view_height;*b=32;}
static struct gl_t {
  float a,b,c,d,n,f;
  void glOrtho(float x,float y,float z,float w,float v,float t){a=x;b=y;c=z;d=w;n=v;f=t;}
} gl;
'''
suffix=Path(__file__).with_name("fixture.cpp").read_text()
full=prefix+window+bitmap+viewport+ui+'\nstatic void project(rect_t*rect,float near_plane,float far_plane){\n'+ortho+'}\n'+suffix
with tempfile.TemporaryDirectory() as t:
    f=Path(t)/"fixture.cpp";f.write_text(full)
    for opt in ("-O0","-O2"):
        for value in (None,0,1):
            exe=Path(t)/"test"
            defines=[] if value is None else [f"-DDUKEMP_XBOX_TRUE_WIDESCREEN={value}"]
            subprocess.run([compiler,"-std=c++17",opt,"-fsanitize=address,undefined","-fno-omit-frame-pointer",*defines,str(f),"-o",str(exe)],check=True)
            # This stack-only numeric test runs under traced CI; LSAN cannot.
            env=dict(os.environ,ASAN_OPTIONS="detect_leaks=0")
            subprocess.run([str(exe)],check=True,env=env)
