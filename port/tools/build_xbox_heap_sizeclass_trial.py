#!/usr/bin/env python3
# Explicit private exact build of the already-published ordinary heap observer.
# Reuses the qualified ordinary baseline and HAL trial; default remains off.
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
src=R.parent/'src/prism3d/mem_sys.cpp';overlay=C/'overlay/files/src/prism3d/mem_sys.cpp';rule=R/'xbox_mem_sys_sizeclass_measure_overlay.json';inc=R/'include/xbox_mem_sys_sizeclass_measure.inc'
assert sha(overlay)=='201be8839f4bd62cc69004fc40049227d4a0ebd24abe156201be4880d2736739'
assert sha(rule)=='4bea70a910b4a7c7f939c1a39419803377888e2a0615bee74d4b0dc430bda464'
assert sha(inc)=='b44d26a869481757834171151abb22d368326d50f99449852bc7df3864c8eda0'
s=overlay.read_text()
for name,a,b in json.loads(rule.read_text())['changes'][0]['edits']:
 assert name=='src/prism3d/mem_sys.cpp' and s.count(a)==1
 s=s.replace(a,b)
gen=O/'mem_sys.cpp';gen.write_text('#line 1 "'+str(src)+'"\n'+s)
row=[x for x in json.loads((C/'compile_commands.json').read_text()) if x['file']==str(src)];assert len(row)==1;row=row[0]
assert pathlib.Path(row['directory'])==C
cmd=shlex.split(row['command']);orig=pathlib.Path(row['output'])
def compile_unit(f,out,enabled=False):
 a=cmd.copy();assert a[-1]==str(src) and a.count('-o')==1
 a[-1]=str(f);a[a.index('-o')+1]=str(out)
 if f!=src:a[1:1]=['-iquote',str(src.parent)]
 if enabled:a[1:1]=['-DDUKEMP_XBOX_MEM_SYS_SIZECLASS_MEASURE=1']
 run(*a)
raw=O/'baseline.obj';compile_unit(src,raw)
assert norm(raw.read_bytes())==norm(orig.read_bytes()),'original compile replay'
off=O/'off.obj';compile_unit(gen,off)
assert norm(raw.read_bytes())==norm(off.read_bytes()),'published observer OFF exact'
on=O/'on.obj';compile_unit(gen,on,True)
isodir=C/'modules/prism3d.dir';original=C/'modules/prism3d.a';member='039_mem_sys.cpp.obj'
old=read(L/'llvm-ar','p',original,member);assert old==(isodir/member).read_bytes()
assert (isodir/'backend.txt').read_text().strip()=='nxdk-coff:/usr/bin/x86_64-linux-gnu-objcopy'
def isolate(inp,out,mapfile):
 run('/usr/bin/x86_64-linux-gnu-objcopy','--redefine-syms='+str(mapfile),'--rename-section','.CRT$XCU=ctor_prism3d$m','--remove-section','.drectve',inp,out)
bi=O/'baseline-iso.obj';isolate(raw,bi,isodir/'names.txt');assert norm(bi.read_bytes())==norm(old)
a=symbols(raw);b=symbols(on);assert not a-b and b-a=={('_duke_mem_sys_sizeclass_receipt','D'),('_GetCurrentThreadId','U')},(a-b,b-a)
names=dict(v.split() for v in (isodir/'names.txt').read_text().splitlines());x='_duke_mem_sys_sizeclass_receipt';assert x not in names;names[x]=x+'.prism3d';namefile=O/'names.txt';namefile.write_text(''.join(a+' '+b+'\n' for a,b in sorted(names.items())))
new=O/member;isolate(on,new,namefile)
assert m.nxdk_coff_ctors(raw,'.CRT$XCU')==m.nxdk_coff_ctors(on,'.CRT$XCU')
assert m.nxdk_coff_ctors(bi,'ctor_prism3d$m')==m.nxdk_coff_ctors(new,'ctor_prism3d$m')
a=symbols(bi);b=symbols(new);assert not a-b and b-a=={('_duke_mem_sys_sizeclass_receipt.prism3d','D'),('_GetCurrentThreadId','U')},(a-b,b-a)
D=O/'members';D.mkdir();entries=read(L/'llvm-ar','t',original).decode().splitlines();assert len(entries)==len(set(entries)) and entries.count(member)==1
for n in entries:
 q=D/n;q.write_bytes(new.read_bytes() if n==member else read(L/'llvm-ar','p',original,n))
 if n!=member:assert q.read_bytes()==(isodir/n).read_bytes()
arc=O/'modules/prism3d.a'
for i in range(0,len(entries),100):run(L/'llvm-ar','qcS',arc,*[D/n for n in entries[i:i+100]])
run(L/'llvm-ar','s',arc);assert read(L/'llvm-ar','t',arc).decode().splitlines()==entries
for n in entries:
 assert read(L/'llvm-ar','p',arc,n)==(D/n).read_bytes()
 if n!=member:assert read(L/'llvm-ar','p',original,n)==(D/n).read_bytes()
print('PASS original compile and isolation, default-OFF exact, one ordinary heap observer member',flush=True)
lines=read('make','-n','-W',B/'src/xbox_pbgl_display.obj','main.exe',cwd=B).decode().splitlines();lines=[x for x in lines if not x.startswith(('make:','echo '))]
assert len(lines)==1 and lines[0].startswith('nxdk-link ')
a=shlex.split(lines[0])
def rep(old,new):
 old=str(old);assert a.count(old)==1,old;a[a.index(old)]=str(new)
rep(B/'src/xbox_pbgl_display.obj',H/'xbox_pbgl_display_transfer.obj');rep(B/'dual-color/owner-objects/xbox_pbkit_color_owner.obj',H/'xbox_pbkit_transfer.obj')
a.insert(a.index(str(H/'xbox_pbkit_transfer.obj')),str(H/'xbox_hal_video_transfer.obj'))
rep('-wholearchive:'+str(original),'-wholearchive:'+str(arc));rep('-out:main.exe','-out:'+str(O/'main.exe'));rep('-map:'+str(B/'main.map'),'-map:'+str(O/'main.map'))
inputs={p for v in a if (p:=pathlib.Path(v.removeprefix('-wholearchive:'))).is_absolute() and p.is_file()}
before={p:sha(p) for p in inputs};run(*a,cwd=B);assert before=={p:sha(p) for p in inputs}
def owners(p,static=False):
 s=p.read_text();assert s.count('Publics by Value')==s.count('Static symbols')==1
 part=s.split('Static symbols')[1] if static else s.split('Publics by Value')[1].split('Static symbols')[0]
 return collections.Counter((r[1],r[-1]) for l in part.splitlines() if len(r:=l.split())>=4 and re.fullmatch('[0-9a-fA-F]{4}:[0-9a-fA-F]{8}',r[0]) and re.fullmatch('[0-9a-fA-F]{16}',r[2]))
old=owners(H/'main.map');new=owners(O/'main.map');assert len(old)>25000 and len(new)>25000
assert not old-new,('missing owner',list((old-new).items())[:12])
assert new-old==collections.Counter({('_duke_mem_sys_sizeclass_receipt.prism3d','prism3d:039_mem_sys.cpp.obj'):1}),('extra owners',list((new-old).items())[:12])
s0=owners(H/'main.map',True);s1=owners(O/'main.map',True);changed={'prism3d:039_mem_sys.cpp.obj'}
assert collections.Counter({p:n for p,n in s0.items() if p[1] not in changed})==collections.Counter({p:n for p,n in s1.items() if p[1] not in changed})
run(N/'tools/cxbe/cxbe','-OUT:'+str(O/'bin/default.xbe'),'-TITLE:Duke Nukem Manhattan Project',O/'main.exe')
b=(O/'bin/default.xbe').read_bytes()[:0x134];assert b[:4]==b'XBEH' and struct.unpack_from('<I',b,0x130)[0]==2097152
print('PASS exact diagnostic heap link, XBE',sha(O/'bin/default.xbe'),flush=True)
