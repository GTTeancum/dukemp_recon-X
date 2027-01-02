#!/usr/bin/env python3
"""Private matched 720p trial of existing startup 128KiB allocation option.
Only actual original main owner compiled with the existing flag; rest of
already qualified HAL + heap-class observer inputs unchanged.
"""
import collections,hashlib,os,pathlib,re,shlex,struct,subprocess,sys
if len(sys.argv)!=8:raise SystemExit('usage: NXDK LLVM PBGL BASELINE HAL_TRIAL HEAP_TRIAL NEW_OUT')
N,L,P,B,H,J,O=map(lambda x:pathlib.Path(x).resolve(),sys.argv[1:]);assert not O.exists();O.mkdir();(O/'bin').mkdir()
env=os.environ.copy();env.update(NXDK_DIR=str(N),PBGL_DIR=str(P),PATH=str(L)+':'+str(N/'bin')+':'+env['PATH'])
def run(*a):subprocess.check_call([str(x) for x in a],env=env,cwd=B)
def read(*a):return subprocess.check_output([str(x) for x in a],env=env,cwd=B,text=True)
def norm(p):
 b=p.read_bytes();assert b[:2]==b'\x4c\x01';return b[:4]+b[8:]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(J/'bin/default.xbe')=='98c0a92116f27b13c580009519bcdb8ac4cc564ee4cd25e1371c592fb1b8cd69'
assert sha(H/'bin/default.xbe')=='77fc932530935f1939404511fcc55ca93456fd8e912996a4c79530624feb115e'
assert read('git','-C',N,'rev-parse','HEAD').strip()=='112f0f4a52076a6db1f8f67c6ca7b118cc9341e9'
assert read('git','-C',P,'rev-parse','HEAD').strip()=='017ab17c4530bf3e2ad446a50de9b18ea6011548'
def recipe(tool,*target):
 lines=read('make','-n',*target).splitlines();commands=[v for v in lines if not v.startswith(('make:','echo '))]
 assert len(commands)==1 and commands[0].startswith(tool+' '),lines
 return shlex.split(commands[0])
src=B/'src/xbox_main.cpp';obj=B/'src/xbox_main.obj';dep=B/'src/xbox_main.cpp.d'
assert sha(src)=='a82c8fd6938f10ced16e41803e6f5908c7b1e27b7eebd46e51f3e3685a2207e6'
cc=recipe('nxdk-cxx','-W',src,obj);ld=recipe('nxdk-link','-W',obj,'main.exe')
def compile_unit(output,depout,enable):
 a=list(cc)
 for flag,old,new in (('-MT',obj,output),('-o',obj,output),('-MF',dep,depout)):
  assert a.count(flag)==1 and a[a.index(flag)+1]==str(old)
  a[a.index(flag)+1]=str(new)
 if enable:a[1:1]=['-DDUKEMP_XBOX_ALLOC_MMAP_128K=1']
 run(*a)
old=O/'main-baseline.obj';compile_unit(old,O/'main-baseline.d',False)
assert norm(old)==norm(obj),'ordinary checkout exact compile replay'
new=O/'xbox_main_mmap128.obj';compile_unit(new,O/'main-mmap128.d',True)
def external(p):
 return {(a[0],a[1]) for a in (line.split() for line in read(L/'llvm-nm','--extern-only','--format=posix',p).splitlines()) if len(a)>=2 and not a[0].startswith('??_C@')}
a=external(obj);b=external(new)
assert not a-b and b-a=={('_duke_xbox_allocator_threshold_receipt','D'),('_dlmallopt','U'),('_dlmalloc_footprint','U'),('__imp__MmQueryStatistics@4','U')},(a-b,b-a)
def rep(a,old,new):
 old=str(old);assert a.count(old)==1,old;a[a.index(old)]=str(new)
rep(ld,obj,new)
rep(ld,B/'src/xbox_pbgl_display.obj',H/'xbox_pbgl_display_transfer.obj')
rep(ld,B/'dual-color/owner-objects/xbox_pbkit_color_owner.obj',H/'xbox_pbkit_transfer.obj')
ld.insert(ld.index(str(H/'xbox_pbkit_transfer.obj')),str(H/'xbox_hal_video_transfer.obj'))
a=[v for v in ld if v.endswith('/modules/prism3d.a')];assert len(a)==1
rep(ld,a[0],'-wholearchive:'+str(J/'modules/prism3d.a'))
rep(ld,'-out:main.exe','-out:'+str(O/'main.exe'));rep(ld,'-map:'+str(B/'main.map'),'-map:'+str(O/'main.map'))
inputs={p for v in ld if (p:=pathlib.Path(v.removeprefix('-wholearchive:'))).is_absolute() and p.is_file()}
before={p:sha(p) for p in inputs};run(*ld);assert before=={p:sha(p) for p in inputs}
def owners(p,static=False):
 s=p.read_text();assert s.count('Publics by Value')==s.count('Static symbols')==1
 part=s.split('Static symbols')[1] if static else s.split('Publics by Value')[1].split('Static symbols')[0]
 return collections.Counter((r[1],r[-1]) for l in part.splitlines() if len(r:=l.split())>=4 and re.fullmatch('[0-9a-fA-F]{4}:[0-9a-fA-F]{8}',r[0]) and re.fullmatch('[0-9a-fA-F]{16}',r[2]))
a=owners(J/'main.map');b=owners(O/'main.map')
a=collections.Counter({(s,new.name if o==obj.name else o):n for (s,o),n in a.items()})
assert not a-b,('missing original owners',list((a-b).items())[:20])
extra=b-a
assert extra[('_duke_xbox_allocator_threshold_receipt',new.name)]==1
# The new diagnostic error literal can be represented by an extra COMDAT;
# prove its exact bytes from the real object section table.
def literal_symbol(p,literal):
 raw=p.read_bytes();assert raw[:2]==b'\x4c\x01';sections=struct.unpack_from('<H',raw,2)[0];symoff,nsyms=struct.unpack_from('<II',raw,8);assert struct.unpack_from('<H',raw,16)[0]==0
 stringoff=symoff+18*nsyms;hits=set();i=0
 while i<nsyms:
  off=symoff+i*18;name=raw[off:off+8]
  if name[:4]==b'\0'*4:
   ni=stringoff+struct.unpack_from('<I',name,4)[0];name=raw[ni:raw.index(b'\0',ni)].decode()
  else:name=name.rstrip(b'\0').decode()
  value,section=struct.unpack_from('<Ih',raw,off+8)
  if name.startswith('??_C@') and 0<section<=sections:
   sec=20+40*(section-1);size,ptr=struct.unpack_from('<II',raw,sec+16)
   if value<size and raw[ptr+value:ptr+value+len(literal)]==literal:hits.add(name)
  i+=1+raw[off+17]
 return hits
literal=literal_symbol(new,b'native allocator threshold rejected\0');assert len(literal)==1
assert extra==collections.Counter({('_duke_xbox_allocator_threshold_receipt',new.name):1,(next(iter(literal)),new.name):1}),list(extra.items())
s0=owners(J/'main.map',True);s1=owners(O/'main.map',True)
assert collections.Counter({p:n for p,n in s0.items() if p[1]!=obj.name})==collections.Counter({p:n for p,n in s1.items() if p[1]!=new.name})
run(N/'tools/cxbe/cxbe','-OUT:'+str(O/'bin/default.xbe'),'-TITLE:Duke Nukem Manhattan Project',O/'main.exe')
b=(O/'bin/default.xbe').read_bytes()[:0x134];assert b[:4]==b'XBEH' and struct.unpack_from('<I',b,0x130)[0]==2097152
print('PASS exact ordinary startup owner overlay, XBE',sha(O/'bin/default.xbe'))
