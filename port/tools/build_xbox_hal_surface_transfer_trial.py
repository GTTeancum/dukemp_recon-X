#!/usr/bin/env python3
"""Explicit private normal-entry HAL transfer trial; ordinary build untouched.

Requires a verified ordinary D16 build and the separately qualified detached
transfer build. Replays the actual baseline display compile, recompiles the
three ownership sources, and relinks from the ordinary recipe with exactly
these three owners changed. All unrelated input files and original symbol
owners must remain equal; this is not a fallback for a failed original guard.
"""
import collections,hashlib,os,pathlib,re,shlex,struct,subprocess,sys
if len(sys.argv)!=6: raise SystemExit('usage: NXDK LLVM PBGL BASELINE NEW_OUT')
N,L,P,B,O=map(lambda x:pathlib.Path(x).resolve(),sys.argv[1:]); R=pathlib.Path(__file__).resolve().parent.parent
assert not O.exists();O.mkdir();(O/'bin').mkdir()
env=os.environ.copy();env.update(NXDK_DIR=str(N),PBGL_DIR=str(P),PATH=str(L)+':'+str(N/'bin')+':'+env['PATH'])
def run(*a):subprocess.check_call([str(x) for x in a],env=env,cwd=B)
def read(*a):return subprocess.check_output([str(x) for x in a],env=env,cwd=B,text=True)
def norm(p):
 b=p.read_bytes();assert b[:2]==b'\x4c\x01';return b[:4]+b[8:]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
assert read('git','-C',N,'rev-parse','HEAD').strip()=='112f0f4a52076a6db1f8f67c6ca7b118cc9341e9'
assert read('git','-C',P,'rev-parse','HEAD').strip()=='017ab17c4530bf3e2ad446a50de9b18ea6011548'
assert read(L/'clang','--version').splitlines()[0]=='clang version 20.1.8 (https://github.com/llvm/llvm-project 87f0227cb60147a26a1eeb4fb06e3b505e9c7261)'
# All exact original compact and checked dual owners must pass before trial.
compact=R/'tools/verify_xbox_pbgl_compact_consumers.py'
sig=read('python3','-I',compact,L,P,R,B,'--d16').strip()
run('python3','-I',compact,L,P,R,B,sig,'--d16')
run('python3','-I',R/'tests/xbox_dual_color/verify.py',B/'dual-color/owner-objects',L/'llvm-nm',B/'main.map','--wrap','--d16')
# Read exact ordinary dry-run recipes. Refuse additional rebuild commands.
def recipe(tool,*target):
 lines=read('make','-n',*target).splitlines()
 commands=[v for v in lines if not v.startswith(('make:','echo '))]
 assert len(commands)==1 and commands[0].startswith(tool+' '),lines
 return shlex.split(commands[0])
display_src=B/'src/xbox_pbgl_display.cpp';display_obj=B/'src/xbox_pbgl_display.obj';display_dep=B/'src/xbox_pbgl_display.cpp.d'
cc=recipe('nxdk-cxx','-W',display_src,display_obj)
ld=recipe('nxdk-link','-W',display_obj,'main.exe')
def replace(a,b,c):
 a=list(a);assert a.count(str(b))==1,b;a[a.index(str(b))]=str(c);return a
def display_compile(src,obj,dep):
 a=list(cc)
 for option,old,new in (('-MT',display_obj,obj),('-o',display_obj,obj),('-MF',display_dep,dep),('-c',None,None)):
  if old is None:continue
  assert a.count(option)==1 and a[a.index(option)+1]==str(old),(option,a)
  a[a.index(option)+1]=str(new)
 a=replace(a,display_src,src)
 if src!=display_src:a[1:1]=['-iquote',str(B/'src')]
 run(*a)
baseline_display=O/'display-baseline.obj'
display_compile(display_src,baseline_display,O/'display-baseline.d')
assert norm(baseline_display)==norm(display_obj),'exact original display replay'
run('python3','-I',R/'tools/prepare_xbox_hal_surface_transfer_display.py',display_src,O/'xbox_pbgl_display_transfer.cpp')
display=O/'xbox_pbgl_display_transfer.obj'
display_compile(O/'xbox_pbgl_display_transfer.cpp',display,O/'display-transfer.d')
kit_src=B/'dual-color/generated/pbkit_d16.c';kit_obj=B/'dual-color/owner-objects/xbox_pbkit_color_owner.obj'
hal_src=N/'lib/hal/video.c';hal_obj=N/'lib/hal/video.obj'
run('python3','-I',R/'tests/xbox_hal_surface_transfer/generate.py',hal_src,kit_src,O/'generated')
hal=O/'xbox_hal_video_transfer.obj';kit=O/'xbox_pbkit_transfer.obj'
run('nxdk-cc','-c',hal_src,'-o',O/'hal-baseline.obj')
run('nxdk-cc','-c',O/'generated/video.c','-o',hal)
flags=['-DDUKEMP_XBOX_DUAL_COLOR_720P=1','-DDUKEMP_XBOX_DX8_D16_DEPTH=1','-I'+str(R/'platform'),'-I'+str(N/'lib/pbkit'),'-O0']
run('nxdk-cc',*flags,'-c',kit_src,'-o',O/'kit-baseline.obj')
run('nxdk-cc',*flags,'-c',O/'generated/pbkit.c','-o',kit)
assert norm(O/'hal-baseline.obj')==norm(hal_obj) and norm(O/'kit-baseline.obj')==norm(kit_obj)
def external(p):
 return {(a[0],a[1]) for a in (line.split() for line in read(L/'llvm-nm','--extern-only','--format=posix',p).splitlines()) if len(a)>=2 and not a[0].startswith('??_C@')}
for base,new,defs,refs in ((hal_obj,hal,{'duke_hal_surface_can_borrow','duke_hal_surface_borrow','duke_hal_surface_is_borrowed','duke_hal_surface_adopt','duke_hal_surface_owned_bytes'},set()),(kit_obj,kit,{'duke_pbkit_hal_detach','duke_pbkit_hal_is_borrowed'},{'duke_hal_surface_can_borrow','duke_hal_surface_borrow','duke_hal_surface_is_borrowed','duke_hal_surface_adopt'})):
 a=external(base);b=external(new);assert not a-b and b-a=={('_'+x,'T') for x in defs}|{('_'+x,'U') for x in refs},(new,a-b,b-a)
a=external(display_obj);b=external(display)
assert not a-b and b-a=={('_duke_hal_transfer_game','D'),('_duke_pbkit_hal_detach','U'),('_duke_pbkit_hal_is_borrowed','U'),('_duke_hal_surface_owned_bytes','U')},(a-b,b-a)
# Bind every original linker input before and after the opt-in trial.
inputs=set()
for v in ld[1:]:
 f=pathlib.Path(v.removeprefix('-wholearchive:'))
 if f.is_absolute() and f.is_file():inputs.add(f)
assert len(inputs)>30 and display_obj in inputs and kit_obj in inputs
before={p:sha(p) for p in inputs}
a=replace(ld,display_obj,display);a=replace(a,kit_obj,kit)
a=replace(a,'-map:'+str(B/'main.map'),'-map:'+str(O/'main.map'))
a=replace(a,'-out:main.exe','-out:'+str(O/'main.exe'))
a.insert(a.index(str(kit)),str(hal))
run(*a)
assert before=={p:sha(p) for p in inputs},'ordinary link input changed'
# Compare public map ownership, not addresses. Every prior public symbol
# remains, independent original archive owners cannot change, and the
# three explicit owner replacements have exactly their proven deltas.
def owner_map(p,static=False):
 raw=p.read_text();assert raw.count('Static symbols')==1 and raw.count('Publics by Value')==1
 section=raw.split('Static symbols')[1] if static else raw.split('Publics by Value')[1].split('Static symbols')[0]
 rows=[l.split() for l in section.splitlines()]
 return collections.Counter((r[1],r[-1]) for r in rows if len(r)>=4 and re.fullmatch(r'[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}',r[0]) and re.fullmatch(r'[0-9A-Fa-f]{16}',r[2]))
a=owner_map(B/'main.map');b=owner_map(O/'main.map')
assert len(a)>25000 and len(b)>25000,'unexpected public map syntax/count'
change={display_obj.name:display.name,kit_obj.name:kit.name,'nxdk_hal:video.obj':hal.name}
expected=collections.Counter()
for (symbol,owner),count in a.items():expected[(symbol,change.get(owner,owner))]+=count
# Exact two assert __FILE__ string COMDATs have a different generated
# source path. Identify them by literal bytes, not a wildcard exclusion.
# One identical "0" assertion string is coalesced between the two changed
# owners. No other public or static owner differences are admitted.
def literal_symbols(p,literal):
 raw=p.read_bytes();assert raw[:2]==b'\x4c\x01'
 sections=struct.unpack_from('<H',raw,2)[0];symoff,nsyms=struct.unpack_from('<II',raw,8)
 assert struct.unpack_from('<H',raw,16)[0]==0
 stringoff=symoff+18*nsyms
 hits=set();i=0
 while i<nsyms:
  off=symoff+18*i
  nm=raw[off:off+8]
  if nm[:4]==b'\0'*4:
   ni=stringoff+struct.unpack_from('<I',nm,4)[0];name=raw[ni:raw.index(b'\0',ni)].decode()
  else:name=nm.rstrip(b'\0').decode()
  val,section=struct.unpack_from('<Ih',raw,off+8)
  if name.startswith('??_C@') and 0<section<=sections:
   sec=20+40*(section-1);size,ptr=struct.unpack_from('<II',raw,sec+16)
   if val<size and raw[ptr+val:ptr+val+len(literal)]==literal:hits.add(name)
  i+=1+raw[off+17]
 return hits
for orig,repl,src,generated in ((kit_obj,kit,kit_src,O/'generated/pbkit.c'),(hal_obj,hal,hal_src,O/'generated/video.c')):
 old=literal_symbols(orig,str(src).encode()+b'\0')
 new=literal_symbols(repl,str(generated).encode()+b'\0')
 assert len(old)==len(new)==1 and old!=new,(orig,old,new)
 oldkey=(next(iter(old)),repl.name);newkey=(next(iter(new)),repl.name)
 assert expected[oldkey]==1 and b[newkey]==1
 del expected[oldkey];expected[newkey]+=1
zero=literal_symbols(kit_obj,b'0\0')&literal_symbols(kit,b'0\0')&literal_symbols(hal_obj,b'0\0')&literal_symbols(hal,b'0\0')
assert len(zero)==1,zero
z=next(iter(zero));z0=(z,kit.name);z1=(z,hal.name)
if expected[z0]==b[z1]==1 and expected[z1]==b[z0]==0:
 del expected[z0];expected[z1]=1
missing=expected-b;extra=b-expected
assert not missing,('missing original owners',list(missing.items())[:30])
allowed={(s,owner) for obj,owner in [(display,display.name),(kit,kit.name),(hal,hal.name)] for s,t in external(obj) if t in ('T','D','B')}
assert all(pair in allowed for pair in extra),('unexpected owners',list(extra.items())[:30])
assert not any(o in change for s,o in b),'old changed owner unexpectedly linked'
assert b[('_duke_hal_transfer_game',display.name)]==1
# Local symbols of unchanged objects must still resolve to the same owners.
sa=owner_map(B/'main.map',True);sb=owner_map(O/'main.map',True)
assert len(sa)>1000 and len(sb)>1000,'unexpected static map syntax/count'
assert collections.Counter({p:n for p,n in sa.items() if p[1] not in change})==collections.Counter({p:n for p,n in sb.items() if p[1] not in change.values()}),'unrelated static ownership changed'
print('PASS ordinary exact ownership: original',len(a),'candidate',len(b),'additive',len(extra))
run(N/'tools/cxbe/cxbe','-OUT:'+str(O/'bin/default.xbe'),'-TITLE:Duke Nukem Manhattan Project',O/'main.exe')
head=(O/'bin/default.xbe').read_bytes()[:0x134]
assert head[:4]==b'XBEH' and struct.unpack_from('<I',head,0x130)[0]==2097152
print('candidate XBE SHA256',sha(O/'bin/default.xbe'))
