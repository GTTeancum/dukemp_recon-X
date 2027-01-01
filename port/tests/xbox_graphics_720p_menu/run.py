"""Hybrid synthetic original Graphics menu list/cycle and mode-string acceptance, no GPU."""
from pathlib import Path
import hashlib,json,subprocess,sys,tempfile,os
d=Path(__file__).resolve().parent;r=d.parents[2];name='src/duke_base/classes/ui_hdl_options_graphics_e.cpp'
def read(f):return (r/f).read_bytes().decode('latin1').replace('\r\n','\n')
overlay=tempfile.TemporaryDirectory()
subprocess.run([sys.executable,'-I',str(r/'port/tools/overlay.py'),overlay.name,'--xbox-gl1',*[str(r/'port'/x) for x in ('xbox_runtime_overlay.json','xbox_texture_overlay.json','xbox_gl1_ui_overlay.json','xbox_true_widescreen_overlay.json','xbox_dx8_d16_overlay.json','xbox_graphics_720p_menu_overlay.json')]],check=True,stdout=subprocess.DEVNULL)
G=(Path(overlay.name)/'files'/name).read_bytes().decode('latin1')
assert len(G.encode('latin1'))==15759 and hashlib.sha256(G.encode('latin1')).hexdigest()=='3d7ff33998ba0601c4914c6852e8d9e058e4e30f0c1b78ec41ccf444de5c5b33',(len(G),hashlib.sha256(G.encode()).hexdigest())
def body(src,first):
 i=src.index(first);j=src.index('\n{',i);depth=0
 for k in range(j+1,len(src)):
  if src[k]=='{':depth+=1
  elif src[k]=='}':
   depth-=1
   if depth==0:return src[i:k+1]+'\n'
 raise AssertionError(first)
P=read('src/prism3d/rend_if.cpp');R=read('src/p3shared/r_device.cpp')
pieces=[]
for f,key in [('src/p3shared/extarg.cpp','bool arg_t::separate('),('src/p3shared/vstring.cpp','int v_atoi(')]:
 pieces.append(body(read(f),key))
for x,k in [(R,'void r_renderer_t::add_mode('),(R,'r_renderer_t::~r_renderer_t('),(P,'int rend_mode_count('),(P,'r_mode_t *rend_mode_get('),(P,'r_mode_t *rend_eval_modestring('),(G,'void graphics_settings_t::set_mode('),(G,'bool ui_hdl_options_graphics_e::has_mode('),(G,'bool ui_hdl_options_graphics_e::is_mode_shown(')]:
 pieces.append(body(x,k))
i=G.index('\t\tint i, n;\n\t\tint count = rend_mode_count(renderer);');j=G.index('\t\tfullscreen =',i);list_body=G[i:j]
i=G.index('\t\tcase 9:\n');j=G.index('\t\tcase 11:\n',i);cycle=G[i:j]
i=G.index('\tif (renderer) {\n\t\tr_mode_t *mode = rend_mode_get(renderer, settings.mode);\n\t\tif (mode) {\n\t\t\tsprintf(str, "%dx%dx%d"');j=G.index('\tsprintf(str, "%d", fullscreen);',i);accept=G[i:j]
methods='void ui_hdl_options_graphics_e::build(){\n'+list_body+'}\nvoid ui_hdl_options_graphics_e::cycle(){switch(9){\n'+cycle+'}}\nvoid ui_hdl_options_graphics_e::accept_mode_string(){char str[64];cvar_t*cvar;\n'+accept+'}\n'
full=((d/'prefix.cpp').read_text()+'\n'.join(pieces)+methods+(d/'suffix.cpp').read_text()).encode()
assert len(full)==11155 and hashlib.sha256(full).hexdigest()=='1f188c6d246063c715d2a960be3baaaf59eda7a04d8125f40474bd8945388508',(len(full),hashlib.sha256(full).hexdigest())
cc=sys.argv[1] if len(sys.argv)>1 else 'clang++'
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2'):
        for arm in (0,1):
            p=Path(tmp)/f'fixture-{opt}-{arm}'
            subprocess.run([cc,'-std=c++17','-O'+opt,'-fsanitize=address,undefined','-fno-omit-frame-pointer','-DDUKEMP_XBOX_TRUE_WIDESCREEN=1','-DDUKEMP_XBOX_DX8_D16_DEPTH=1','-DDUKEMP_XBOX_DUAL_COLOR_720P=1',f'-DDUKEMP_XBOX_GRAPHICS_720P_MENU={arm}','-x','c++','-o',str(p),'-'],input=full,check=True)
            subprocess.run([str(p)],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
