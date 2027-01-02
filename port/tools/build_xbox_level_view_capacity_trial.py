#!/usr/bin/env python3
"""Exact original completed level-view capacity observation plus existing ordinary heap census.
No allocation policy or runtime source change.
"""
import collections,hashlib,importlib.util,json,os,pathlib,re,shlex,struct,subprocess,sys
if len(sys.argv)!=10:raise SystemExit('usage NXDK LLVM PBGL BASELINE HAL_TRIAL HEAP_TRIAL CORE LEVEL_VIEW_ON_CORE NEW_OUT')
N,L,P,B,H,J,C,Q,O=map(lambda v:pathlib.Path(v).resolve(),sys.argv[1:]);R=pathlib.Path(__file__).resolve().parent.parent
assert not O.exists();O.mkdir();(O/'bin').mkdir();(O/'modules').mkdir()
env=os.environ.copy();env.update(NXDK_DIR=str(N),PBGL_DIR=str(P),PATH=str(L)+':'+str(N/'bin')+':'+env['PATH'])
def run(*a,cwd=C):subprocess.check_call([str(x) for x in a],env=env,cwd=cwd)
def read(*a,cwd=C):return subprocess.check_output([str(x) for x in a],env=env,cwd=cwd)
def norm(b):assert b[:2]==b'\x4c\x01';return b[:4]+b[8:]
def symbols(p):
 return {(q[0],q[1]) for q in (x.split() for x in read(L/'llvm-nm','--extern-only','--format=posix',p).decode().splitlines()) if len(q)>=2 and not q[0].startswith('??_C@')}
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(J/'bin/default.xbe')=='98c0a92116f27b13c580009519bcdb8ac4cc564ee4cd25e1371c592fb1b8cd69'
assert sha(H/'bin/default.xbe')=='77fc932530935f1939404511fcc55ca93456fd8e912996a4c79530624feb115e'
assert read('git','-C',N,'rev-parse','HEAD').decode().strip()=='112f0f4a52076a6db1f8f67c6ca7b118cc9341e9'
assert read('git','-C',P,'rev-parse','HEAD').decode().strip()=='017ab17c4530bf3e2ad446a50de9b18ea6011548'
spec=importlib.util.spec_from_file_location('module_tools',R/'tools/modules.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
src=R.parent/'src/duke_base/classes/map_e.cpp'
assert sha(C/'overlay/files/src/duke_base/classes/map_e.cpp')=='5dbb5343ceb4f7a1d625d9b761e8217ca01a6105a9e71979eeca7251298f12c8'
assert sha(Q/'overlay/files/src/duke_base/classes/map_e.cpp')=='97c0c674e4d5648845ec5ad812c2160587d2612bbbcda02b222560a8b89f324f'
assert sha(R/'include/xbox_level_view_capacity_measure.inc')=='cf4770bb8a57b1ff82dce66cfc12ab40482b5470a9b14c42a203e0933bb62a3a'
def recipe(where):
 row=[x for x in json.loads((where/'compile_commands.json').read_text()) if x['file']==str(src)];assert len(row)==1;row=row[0];assert pathlib.Path(row['directory'])==where
 return shlex.split(row['command']),pathlib.Path(row['output'])
def compile_unit(where,out):
 a,orig=recipe(where);assert a[-1]==str(src) and a.count('-o')==1
 a[a.index('-o')+1]=str(out);run(*a,cwd=where);return orig
def nh(p):
 b=bytearray(p.read_bytes());assert b[:2]==b'\x4c\x01';b[4:8]=b'\0'*4;return hashlib.sha256(b).hexdigest()
raw=O/'baseline.obj';orig=compile_unit(C,raw)
assert norm(raw.read_bytes())==norm(orig.read_bytes()) and nh(raw)=='344f99d1384671852fc8bb49a3f9187f1ead645558422f7601c59c92031ec703'
on=O/'on.obj';compile_unit(Q,on);assert nh(on)=='c43bf72bc7f5fe0076f743ca86c4ea2d12db8cdbfd7b2b21a9f23033791830df'
isodir=C/'modules/duke_base.dir';original=C/'modules/duke_base.a';member='248_map_e.cpp.obj'
assert sha(original)=='a9ab6a82a0d8ca9f95429469670e4eadb4704cdee9edc9422f12edcc92cf7c53'
old=read(L/'llvm-ar','p',original,member);assert old==(isodir/member).read_bytes()
assert (isodir/'backend.txt').read_text().strip()=='nxdk-coff:/usr/bin/x86_64-linux-gnu-objcopy'
names=O/'names.txt';names.write_text((isodir/'names.txt').read_text()+'_duke_xbox_level_view_capacity_receipt _duke_xbox_level_view_capacity_receipt.duke_base\n')
def isolate(inp,out,enabled=False):
 run('/usr/bin/x86_64-linux-gnu-objcopy','--redefine-syms='+str(names if enabled else isodir/'names.txt'),'--rename-section','.CRT$XCU=ctor_duke_base$m','--remove-section','.drectve',inp,out)
bi=O/'baseline-iso.obj';isolate(raw,bi);assert norm(bi.read_bytes())==norm(old) and nh(bi)=='515670b5843ae226e9e82d9940af65ab94fe80b97ea543b4cff25952a96f3e17'
expected={('_duke_xbox_level_view_capacity_receipt','D'),('_GetCurrentThreadId','U'),('?port_block_size@@YAIPAX@Z','U')}
a=symbols(raw);b=symbols(on);assert not a-b and b-a==expected,(a-b,b-a)
new=O/member;isolate(on,new,True);assert nh(new)=='8ed0de5c907b998b7cd7c5c700334046427dd0b235ea328ff203ca013885a1f7'
assert m.nxdk_coff_ctors(raw,'.CRT$XCU')==m.nxdk_coff_ctors(on,'.CRT$XCU')
assert m.nxdk_coff_ctors(bi,'ctor_duke_base$m')==m.nxdk_coff_ctors(new,'ctor_duke_base$m')
a=symbols(bi);b=symbols(new);assert not a-b and b-a==(expected-{('_duke_xbox_level_view_capacity_receipt','D')}|{('_duke_xbox_level_view_capacity_receipt.duke_base','D')}),(a-b,b-a)
D=O/'members';D.mkdir();entries=read(L/'llvm-ar','t',original).decode().splitlines();assert len(entries)==len(set(entries)) and entries.count(member)==1
for n in entries:
 q=D/n;q.write_bytes(new.read_bytes() if n==member else read(L/'llvm-ar','p',original,n))
 if n!=member:assert q.read_bytes()==(isodir/n).read_bytes()
arc=O/'modules/duke_base.a'
for i in range(0,len(entries),100):run(L/'llvm-ar','qcS',arc,*[D/n for n in entries[i:i+100]])
run(L/'llvm-ar','s',arc);assert read(L/'llvm-ar','t',arc).decode().splitlines()==entries
for n in entries:
 assert read(L/'llvm-ar','p',arc,n)==(D/n).read_bytes()
 if n!=member:assert read(L/'llvm-ar','p',original,n)==(D/n).read_bytes()
print('PASS exact baseline source replay/isolation, one observer member, all other',len(entries)-1,'unchanged',flush=True)
lines=read('make','-n','-W',B/'src/xbox_pbgl_display.obj','main.exe',cwd=B).decode().splitlines();lines=[x for x in lines if not x.startswith(('make:','echo '))]
assert len(lines)==1 and lines[0].startswith('nxdk-link ')
a=shlex.split(lines[0])
def rep(old,new):
 old=str(old);assert a.count(old)==1,old;a[a.index(old)]=str(new)
rep(B/'src/xbox_pbgl_display.obj',H/'xbox_pbgl_display_transfer.obj');rep(B/'dual-color/owner-objects/xbox_pbkit_color_owner.obj',H/'xbox_pbkit_transfer.obj')
a.insert(a.index(str(H/'xbox_pbkit_transfer.obj')),str(H/'xbox_hal_video_transfer.obj'))
rep('-wholearchive:'+str(C/'modules/prism3d.a'),'-wholearchive:'+str(J/'modules/prism3d.a'))
rep('-wholearchive:'+str(original),'-wholearchive:'+str(arc));rep('-out:main.exe','-out:'+str(O/'main.exe'));rep('-map:'+str(B/'main.map'),'-map:'+str(O/'main.map'))
inputs={p for v in a if (p:=pathlib.Path(v.removeprefix('-wholearchive:'))).is_absolute() and p.is_file()}
before={p:sha(p) for p in inputs};run(*a,cwd=B);assert before=={p:sha(p) for p in inputs}
def owners(p,static=False):
 s=p.read_text();assert s.count('Publics by Value')==s.count('Static symbols')==1
 part=s.split('Static symbols')[1] if static else s.split('Publics by Value')[1].split('Static symbols')[0]
 return collections.Counter((r[1],r[-1]) for l in part.splitlines() if len(r:=l.split())>=4 and re.fullmatch('[0-9a-fA-F]{4}:[0-9a-fA-F]{8}',r[0]) and re.fullmatch('[0-9a-fA-F]{16}',r[2]))
old=owners(J/'main.map');new=owners(O/'main.map');assert len(old)>25000 and len(new)>25000
assert not old-new,('missing owner',list((old-new).items())[:12])
assert new-old==collections.Counter({('_duke_xbox_level_view_capacity_receipt.duke_base','duke_base:248_map_e.cpp.obj'):1}),('extra owners',list((new-old).items())[:12])
s0=owners(J/'main.map',True);s1=owners(O/'main.map',True);changed={'duke_base:248_map_e.cpp.obj'}
assert collections.Counter({p:n for p,n in s0.items() if p[1] not in changed})==collections.Counter({p:n for p,n in s1.items() if p[1] not in changed})
assert not s0-s1 and s1-s0==collections.Counter({
 ('?lvc_apply@@YA_NABUlvc_slot_t@@_N@Z','duke_base:248_map_e.cpp.obj'):1,
 ('?lvc_enter@@YA_N_N@Z','duke_base:248_map_e.cpp.obj'):1,
 ('?lvc_valid@@YA_NADUlvc_receipt_t@@@Z','duke_base:248_map_e.cpp.obj'):1,
 ('_lvc_busy','duke_base:248_map_e.cpp.obj'):1,
 ('_lvc_pending','duke_base:248_map_e.cpp.obj'):1,
 ('_lvc_slots','duke_base:248_map_e.cpp.obj'):1})
def imports(p):
 return [x.strip() for x in read(L/'llvm-readobj','--coff-imports',p).decode().splitlines() if x.strip().startswith(('Name:','Symbol:'))]
assert len(imports(J/'main.exe'))==89 and imports(J/'main.exe')==imports(O/'main.exe')

run(N/'tools/cxbe/cxbe','-OUT:'+str(O/'bin/default.xbe'),'-TITLE:Duke Nukem Manhattan Project',O/'main.exe')
b=(O/'bin/default.xbe').read_bytes()[:0x134];assert b[:4]==b'XBEH' and struct.unpack_from('<I',b,0x130)[0]==2097152
print('PASS exact level-view and heap-owner link, XBE',sha(O/'bin/default.xbe'),flush=True)
