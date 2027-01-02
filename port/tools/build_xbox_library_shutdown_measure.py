#!/usr/bin/env python3
"""Read-only library unload diagnostic for the opt-in HAL transfer trial.
Compile two actual source units; preserve every other archive member.
No original startup/gameplay state, allocator, display or retirement change.
"""
import collections,hashlib,importlib.util,json,os,pathlib,re,shlex,struct,subprocess,sys
if len(sys.argv)!=8:raise SystemExit('usage NXDK LLVM PBGL BASELINE HAL_TRIAL CORE NEW_OUT')
N,L,P,B,H,C,O=map(lambda v:pathlib.Path(v).resolve(),sys.argv[1:]);R=pathlib.Path(__file__).resolve().parent.parent
assert not O.exists();O.mkdir();(O/'bin').mkdir();(O/'modules').mkdir()
env=os.environ.copy();env.update(NXDK_DIR=str(N),PBGL_DIR=str(P),PATH=str(L)+':'+str(N/'bin')+':'+env['PATH'])
def run(*a,cwd=C):subprocess.check_call([str(x) for x in a],env=env,cwd=cwd)
def read(*a,cwd=C):return subprocess.check_output([str(x) for x in a],env=env,cwd=cwd)
def norm(b):assert b[:2]==b'\x4c\x01';return b[:4]+b[8:]
def symbols(p):
 return {(q[0],q[1]) for q in (x.split() for x in read(L/'llvm-nm','--extern-only','--format=posix',p).decode().splitlines()) if len(q)>=2 and not q[0].startswith('??_C@')}
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(H/'bin/default.xbe')=='77fc932530935f1939404511fcc55ca93456fd8e912996a4c79530624feb115e'
assert read('git','-C',N,'rev-parse','HEAD').decode().strip()=='112f0f4a52076a6db1f8f67c6ca7b118cc9341e9'
assert read('git','-C',P,'rev-parse','HEAD').decode().strip()=='017ab17c4530bf3e2ad446a50de9b18ea6011548'
spec=importlib.util.spec_from_file_location('module_tools',R/'tools/modules.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
src=R.parent/'src'
run('python3','-I',R/'tools/prepare_xbox_library_shutdown_measure.py',C/'overlay/files/src/prism3d/sys.cpp',src/'gl/gl_dll.cpp',src/'prism3d/sys.cpp',O/'generated')
compile_db=json.loads((C/'compile_commands.json').read_text())
for mod,rel,member in (('prism3d','prism3d/sys.cpp','003_sys.cpp.obj'),('gl','gl/gl_dll.cpp','000_gl_dll.cpp.obj')):
 srcpath=src/rel; row=[x for x in compile_db if x['file']==str(srcpath)];assert len(row)==1;row=row[0];assert pathlib.Path(row['directory'])==C
 cmd=shlex.split(row['command']);orig=pathlib.Path(row['output'])
 def compile_unit(s,out):
  a=cmd.copy();assert a.count('-o')==a.count('-c')==1 and a[-1]==str(srcpath)
  a[-1]=str(s);a[a.index('-o')+1]=str(out)
  if s!=srcpath:a[1:1]=['-iquote',str(srcpath.parent)]
  run(*a)
 D=O/mod;D.mkdir();raw=D/'baseline.obj';compile_unit(srcpath,raw)
 assert norm(raw.read_bytes())==norm(orig.read_bytes()),('compile replay',mod)
 archive=C/'modules'/(mod+'.a');isodir=C/'modules'/(mod+'.dir')
 old=read(L/'llvm-ar','p',archive,member)
 assert old==(isodir/member).read_bytes()
 backend=(isodir/'backend.txt').read_text().strip()
 assert backend=='nxdk-coff:/usr/bin/x86_64-linux-gnu-objcopy'
 objcopy=backend.split(':',1)[1];names=(isodir/'names.txt').read_text()
 def isolate(inp,out,mapfile):
  run(objcopy,'--redefine-syms='+str(mapfile),'--rename-section','.CRT$XCU=ctor_'+mod+'$m','--remove-section','.drectve',inp,out)
 baseline_iso=D/'baseline-iso.obj';isolate(raw,baseline_iso,isodir/'names.txt')
 assert norm(baseline_iso.read_bytes())==norm(old),('namespace replay',mod)
 newraw=D/'raw.obj';compile_unit(O/'generated'/srcpath.name,newraw)
 n0=symbols(raw);n1=symbols(newraw)
 expected={('_duke_library_shutdown_note','T'),('_duke_library_shutdown_measure','D')} if mod=='prism3d' else {('_duke_library_shutdown_note','U')}
 assert not n0-n1 and n1-n0==expected,(mod,n0-n1,n1-n0)
 additions={x:x+'.prism3d' for x,t in expected}
 assert all(x not in dict(v.split() for v in names.splitlines()) for x in additions)
 rename=dict(v.split() for v in names.splitlines());rename.update(additions)
 namefile=D/'names.txt';namefile.write_text(''.join(a+' '+b+'\n' for a,b in sorted(rename.items())))
 new=D/member;isolate(newraw,new,namefile)
 assert m.nxdk_coff_ctors(raw,'.CRT$XCU')==m.nxdk_coff_ctors(newraw,'.CRT$XCU'),'constructor changes'
 assert m.nxdk_coff_ctors(baseline_iso,'ctor_'+mod+'$m')==m.nxdk_coff_ctors(new,'ctor_'+mod+'$m'),'isolated constructor changes'
 n0=symbols(baseline_iso);n1=symbols(new)
 assert not n0-n1 and n1-n0=={(additions[x],t) for x,t in expected},(mod,n0-n1,n1-n0)
 # Rebuild only this archive with identical order and exact unchanged members.
 entries=read(L/'llvm-ar','t',archive).decode().splitlines()
 assert len(entries)==len(set(entries)) and entries.count(member)==1
 out=O/'modules'/(mod+'.a')
 for name in entries:
  if name==member:continue
  f=D/name;f.write_bytes(read(L/'llvm-ar','p',archive,name));assert f.read_bytes()==(isodir/name).read_bytes()
 for i in range(0,len(entries),100):run(L/'llvm-ar','qcS',out,*[D/n for n in entries[i:i+100]])
 run(L/'llvm-ar','s',out);assert read(L/'llvm-ar','t',out).decode().splitlines()==entries
 for name in entries:
  assert read(L/'llvm-ar','p',out,name)==(D/name).read_bytes()
  if name!=member:assert read(L/'llvm-ar','p',archive,name)==(D/name).read_bytes()
 print('PASS exact original module replay, only one diagnostic member',mod,len(entries),flush=True)
# Reuse ordinary link recipe and the previously verified explicit HAL owners.
lines=read('make','-n','-W',B/'src/xbox_pbgl_display.obj','main.exe',cwd=B).decode().splitlines()
lines=[x for x in lines if not x.startswith(('make:','echo '))]
assert len(lines)==1 and lines[0].startswith('nxdk-link ')
a=shlex.split(lines[0])
def rep(old,new):
 old=str(old);assert a.count(old)==1,old;a[a.index(old)]=str(new)
rep(B/'src/xbox_pbgl_display.obj',H/'xbox_pbgl_display_transfer.obj')
rep(B/'dual-color/owner-objects/xbox_pbkit_color_owner.obj',H/'xbox_pbkit_transfer.obj')
a.insert(a.index(str(H/'xbox_pbkit_transfer.obj')),str(H/'xbox_hal_video_transfer.obj'))
for mod in ('gl','prism3d'):rep('-wholearchive:'+str(C/'modules'/(mod+'.a')),'-wholearchive:'+str(O/'modules'/(mod+'.a')))
rep('-out:main.exe','-out:'+str(O/'main.exe'));rep('-map:'+str(B/'main.map'),'-map:'+str(O/'main.map'))
inputs={p for v in a if (p:=pathlib.Path(v.removeprefix('-wholearchive:'))).is_absolute() and p.is_file()}
before={p:sha(p) for p in inputs};run(*a,cwd=B);assert before=={p:sha(p) for p in inputs}
def owners(p,static=False):
 s=p.read_text();assert s.count('Publics by Value')==s.count('Static symbols')==1
 part=s.split('Static symbols')[1] if static else s.split('Publics by Value')[1].split('Static symbols')[0]
 return collections.Counter((r[1],r[-1]) for l in part.splitlines() if len(r:=l.split())>=4 and re.fullmatch('[0-9a-fA-F]{4}:[0-9a-fA-F]{8}',r[0]) and re.fullmatch('[0-9a-fA-F]{16}',r[2]))
old=owners(H/'main.map');new=owners(O/'main.map');assert len(old)>25000 and len(new)>25000
assert not old-new,('missing owner',list((old-new).items())[:12])
assert new-old==collections.Counter({('_duke_library_shutdown_note.prism3d','prism3d:003_sys.cpp.obj'):1,('_duke_library_shutdown_measure.prism3d','prism3d:003_sys.cpp.obj'):1}),('extra owners',list((new-old).items())[:12])
s0=owners(H/'main.map',True);s1=owners(O/'main.map',True)
changed={'gl:000_gl_dll.cpp.obj','prism3d:003_sys.cpp.obj'}
assert collections.Counter({p:n for p,n in s0.items() if p[1] not in changed})==collections.Counter({p:n for p,n in s1.items() if p[1] not in changed})
run(N/'tools/cxbe/cxbe','-OUT:'+str(O/'bin/default.xbe'),'-TITLE:Duke Nukem Manhattan Project',O/'main.exe')
b=(O/'bin/default.xbe').read_bytes()[:0x134];assert b[:4]==b'XBEH' and struct.unpack_from('<I',b,0x130)[0]==2097152
print('PASS exact diagnostic link, XBE',sha(O/'bin/default.xbe'),flush=True)
