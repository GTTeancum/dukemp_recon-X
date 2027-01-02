#!/usr/bin/env python3
"""Exact one original Granny owner observation plus existing ordinary heap census.
No allocation policy or runtime source change.
"""
import collections,hashlib,importlib.util,json,os,pathlib,re,shlex,struct,subprocess,sys
if len(sys.argv)!=9:raise SystemExit('usage NXDK LLVM PBGL BASELINE HAL_TRIAL HEAP_TRIAL CORE NEW_OUT')
N,L,P,B,H,J,C,O=map(lambda v:pathlib.Path(v).resolve(),sys.argv[1:]);R=pathlib.Path(__file__).resolve().parent.parent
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
src=R/'granny/win32.cpp';assert sha(src)=='8dbfe7d55f14ea4da22563cacdfd7ae9f547ed0cf66bf239212571e6e229066a'
row=[x for x in json.loads((C/'compile_commands.json').read_text()) if x['file']==str(src)];assert len(row)==1;row=row[0];assert pathlib.Path(row['directory'])==C
cmd=shlex.split(row['command']);orig=pathlib.Path(row['output'])
def compile_unit(out,enabled=False):
 a=cmd.copy();assert a[-1]==str(src) and a.count('-o')==1
 a[a.index('-o')+1]=str(out)
 if enabled:a[1:1]=['-DDUKEMP_XBOX_GRANNY_HEAP_MEASURE=1','-DDUKEMP_XBOX_GRANNY_HEAP_BINS=1']
 run(*a)
raw=O/'baseline.obj';compile_unit(raw)
assert norm(raw.read_bytes())==norm(orig.read_bytes()),'original compile replay'
on=O/'on.obj';compile_unit(on,True)
isodir=C/'modules/granny.dir';original=C/'modules/granny.a';member='085_win32.cpp.obj'
old=read(L/'llvm-ar','p',original,member);assert old==(isodir/member).read_bytes()
assert (isodir/'backend.txt').read_text().strip()=='nxdk-coff:/usr/bin/x86_64-linux-gnu-objcopy'
def isolate(inp,out,mapfile):
 run('/usr/bin/x86_64-linux-gnu-objcopy','--redefine-syms='+str(mapfile),'--rename-section','.CRT$XCU=ctor_granny$m','--remove-section','.drectve',inp,out)
bi=O/'baseline-iso.obj';isolate(raw,bi,isodir/'names.txt');assert norm(bi.read_bytes())==norm(old)
a=symbols(raw);b=symbols(on)
assert not a-b and b-a=={('_duke_granny_heap_receipt','D'),('_duke_granny_heap_bins_receipt','D'),('_GetCurrentThreadId','U'),('?port_block_size@@YAIPAX@Z','U')},(a-b,b-a)
names=dict(v.split() for v in (isodir/'names.txt').read_text().splitlines())
for x in ('_duke_granny_heap_receipt','_duke_granny_heap_bins_receipt'):
 assert x not in names;names[x]=x+'.granny'
namefile=O/'names.txt';namefile.write_text(''.join(a+' '+b+'\n' for a,b in sorted(names.items())))
new=O/member;isolate(on,new,namefile)
assert m.nxdk_coff_ctors(raw,'.CRT$XCU')==m.nxdk_coff_ctors(on,'.CRT$XCU')
assert m.nxdk_coff_ctors(bi,'ctor_granny$m')==m.nxdk_coff_ctors(new,'ctor_granny$m')
a=symbols(bi);b=symbols(new);assert not a-b and b-a=={('_duke_granny_heap_receipt.granny','D'),('_duke_granny_heap_bins_receipt.granny','D'),('_GetCurrentThreadId','U'),('?port_block_size@@YAIPAX@Z','U')},(a-b,b-a)
D=O/'members';D.mkdir();entries=read(L/'llvm-ar','t',original).decode().splitlines();assert len(entries)==len(set(entries)) and entries.count(member)==1
for n in entries:
 q=D/n;q.write_bytes(new.read_bytes() if n==member else read(L/'llvm-ar','p',original,n))
 if n!=member:assert q.read_bytes()==(isodir/n).read_bytes()
arc=O/'modules/granny.a'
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
assert new-old==collections.Counter({('_duke_granny_heap_receipt.granny','granny:085_win32.cpp.obj'):1,('_duke_granny_heap_bins_receipt.granny','granny:085_win32.cpp.obj'):1}),('extra owners',list((new-old).items())[:12])
s0=owners(J/'main.map',True);s1=owners(O/'main.map',True);changed={'granny:085_win32.cpp.obj'}
assert collections.Counter({p:n for p,n in s0.items() if p[1] not in changed})==collections.Counter({p:n for p,n in s1.items() if p[1] not in changed})
run(N/'tools/cxbe/cxbe','-OUT:'+str(O/'bin/default.xbe'),'-TITLE:Duke Nukem Manhattan Project',O/'main.exe')
b=(O/'bin/default.xbe').read_bytes()[:0x134];assert b[:4]==b'XBEH' and struct.unpack_from('<I',b,0x130)[0]==2097152
print('PASS exact dual heap-owner link, XBE',sha(O/'bin/default.xbe'),flush=True)
