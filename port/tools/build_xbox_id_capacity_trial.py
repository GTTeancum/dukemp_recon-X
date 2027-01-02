#!/usr/bin/env python3
"""Exact original shared ID capacity observation plus existing ordinary heap census.
No allocation policy or runtime source change.
"""
import collections,hashlib,importlib.util,json,os,pathlib,re,shlex,struct,subprocess,sys
if len(sys.argv)!=10:raise SystemExit('usage NXDK LLVM PBGL BASELINE HAL_TRIAL HEAP_TRIAL CORE ID_ON_CORE NEW_OUT')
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
src=R.parent/'src/p3shared/id_sys.cpp'
assert sha(C/'overlay/files/src/p3shared/id_sys.cpp')=='d4e5a4bfd7e2919f72698b1f16980b58719c4ac9d274e80f69afb31bc36b7cd5'
assert sha(Q/'overlay/files/src/p3shared/id_sys.cpp')=='00d98398cb1fdad651d36c7945ccf66d7f415e8facf3d3c15b5f4983b45c3745'
assert sha(R/'include/xbox_id_capacity_measure.inc')=='6344f652fed7d9effe20d16da1beddacb8a374b4a4c6a0475547d215e3aa1661'
def recipe(where):
 row=[x for x in json.loads((where/'compile_commands.json').read_text()) if x['file']==str(src)];assert len(row)==1;row=row[0];assert pathlib.Path(row['directory'])==where
 return shlex.split(row['command']),pathlib.Path(row['output'])
def compile_unit(where,out):
 a,orig=recipe(where);assert a[-1]==str(src) and a.count('-o')==1
 a[a.index('-o')+1]=str(out);run(*a,cwd=where);return orig
def nh(p):
 b=bytearray(p.read_bytes());assert b[:2]==b'\x4c\x01';b[4:8]=b'\0'*4;return hashlib.sha256(b).hexdigest()
raw=O/'baseline.obj';orig=compile_unit(C,raw)
assert norm(raw.read_bytes())==norm(orig.read_bytes()) and nh(raw)=='f54058da874612e8f6e7cbb9fb1cb16b35c6b3723c54d79c9226e0b703db6010'
on=O/'on.obj';compile_unit(Q,on);assert nh(on)=='702be880b65d80b98a865496277938daf46f8f289b332d07f94cd5d3e4e24ffc'
isodir=C/'modules/p3shared.dir';original=C/'modules/p3shared.a';member='043_id_sys.cpp.obj'
assert sha(original)=='f05be06dfd10b1d6f2bb246fc3859d40197ca7e3d47b3695423bb30ec35a539e'
old=read(L/'llvm-ar','p',original,member);assert old==(isodir/member).read_bytes()
assert (isodir/'backend.txt').read_text().strip()=='nxdk-coff:/usr/bin/x86_64-linux-gnu-objcopy'
def isolate(inp,out):
 run('/usr/bin/x86_64-linux-gnu-objcopy','--redefine-syms='+str(isodir/'names.txt'),'--rename-section','.CRT$XCU=ctor_p3shared$m','--remove-section','.drectve',inp,out)
bi=O/'baseline-iso.obj';isolate(raw,bi);assert norm(bi.read_bytes())==norm(old) and nh(bi)=='a30277bd29007a07df6a6e19104ab3e8c79ed26627d018f7d8580c15433211b2'
expected={('_duke_xbox_id_capacity_receipt','D'),('_GetCurrentThreadId','U'),('?port_block_size@@YAIPAX@Z','U')}
a=symbols(raw);b=symbols(on);assert not a-b and b-a==expected,(a-b,b-a)
new=O/member;isolate(on,new);assert nh(new)=='5a266afd7a25dfbcbf32a902f1bf8f2e29eb4dde8e2a44153b4dcaeb0646f4ab'
assert m.nxdk_coff_ctors(raw,'.CRT$XCU')==m.nxdk_coff_ctors(on,'.CRT$XCU')
assert m.nxdk_coff_ctors(bi,'ctor_p3shared$m')==m.nxdk_coff_ctors(new,'ctor_p3shared$m')
a=symbols(bi);b=symbols(new);assert not a-b and b-a==expected,(a-b,b-a)
D=O/'members';D.mkdir();entries=read(L/'llvm-ar','t',original).decode().splitlines();assert len(entries)==len(set(entries)) and entries.count(member)==1
for n in entries:
 q=D/n;q.write_bytes(new.read_bytes() if n==member else read(L/'llvm-ar','p',original,n))
 if n!=member:assert q.read_bytes()==(isodir/n).read_bytes()
arc=O/'modules/p3shared.a'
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
assert new-old==collections.Counter({('_duke_xbox_id_capacity_receipt','p3shared:043_id_sys.cpp.obj'):1}),('extra owners',list((new-old).items())[:12])
s0=owners(J/'main.map',True);s1=owners(O/'main.map',True);changed={'p3shared:043_id_sys.cpp.obj'}
assert collections.Counter({p:n for p,n in s0.items() if p[1] not in changed})==collections.Counter({p:n for p,n in s1.items() if p[1] not in changed})
assert not s0-s1 and s1-s0==collections.Counter({
 ('?idcap_note@@YAXIH_NIH0II@Z','p3shared:043_id_sys.cpp.obj'):1,
 ('?idcap_valid@@YA_NADUidcap_receipt_t@@@Z','p3shared:043_id_sys.cpp.obj'):1,
 ('_idcap_busy','p3shared:043_id_sys.cpp.obj'):1})
def imports(p):
 return [x.strip() for x in read(L/'llvm-readobj','--coff-imports',p).decode().splitlines() if x.strip().startswith(('Name:','Symbol:'))]
assert len(imports(J/'main.exe'))==89 and imports(J/'main.exe')==imports(O/'main.exe')

run(N/'tools/cxbe/cxbe','-OUT:'+str(O/'bin/default.xbe'),'-TITLE:Duke Nukem Manhattan Project',O/'main.exe')
b=(O/'bin/default.xbe').read_bytes()[:0x134];assert b[:4]==b'XBEH' and struct.unpack_from('<I',b,0x130)[0]==2097152
print('PASS exact ID and heap-owner link, XBE',sha(O/'bin/default.xbe'),flush=True)
