#!/usr/bin/env python3
"""Link the existing 1536 KiB entry guard into exact qualified 720 HAL/SDK trial.

Isolated diagnostic only. No source changes, no default change, no game data.
"""
import argparse, collections, hashlib, json, os, pathlib, re, shlex, struct, subprocess

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--workspace',type=pathlib.Path,required=True)
p.add_argument('--out',type=pathlib.Path,required=True)
a=p.parse_args()
if not __debug__:raise SystemExit('HOLD: exact verifier requires assertions')
W=a.workspace.resolve(strict=True); O=a.out.resolve();assert O.is_relative_to(W) and not O.exists();O.mkdir()
N=W/'lij-private/toolchain/nxdk-112f0f4a';L=W/'lij-private/toolchain/llvm/LLVM-20.1.8-Linux-X64/bin';B=W/'duke-work/recovered3-game-hd-thumbnail';P=W/'duke-private/deps/pbgl';H=W/'duke-private/hal-surface-game-trial-r3';R=W/'duke-private/sdl-video-size-720hal-trial-r1/candidate';S=B/'src/xbox_main.cpp';M=B/'src/xbox_main.obj'
env=dict(os.environ,NXDK_DIR=str(N),PBGL_DIR=str(P),PATH=str(L)+':'+str(N/'bin')+':'+os.environ['PATH'])
def run(*argv,cwd=B):return subprocess.check_output([str(x) for x in argv],env=env,cwd=cwd)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def norm(b):assert b[:2]==b'\x4c\x01';return hashlib.sha256(b[:4]+b'\0'*4+b[8:]).hexdigest()
def pe_norm(path):
 b=bytearray(path.read_bytes());h=struct.unpack_from('<I',b,0x3c)[0];assert b[h:h+4]==b'PE\0\0';b[h+8:h+12]=b'\0'*4;return b
def mapids(path):
 out=collections.Counter();ctors=[];kind='public'
 for ln in path.read_text().splitlines():
  if ln.strip()=='Static symbols':kind='static'
  w=ln.split()
  if len(w)==4 and re.fullmatch(r'[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}',w[0]) and re.fullmatch(r'[0-9A-Fa-f]{16}',w[2]):out[(kind,w[0][:4],w[1],w[-1])]+=1
  elif len(w)==4 and re.fullmatch(r'[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}',w[0]) and re.fullmatch(r'[0-9A-Fa-f]{8}H',w[1]) and w[2].startswith('ctor_'):ctors.append((w[0][:4],w[1],w[2],w[3]))
 return out,ctors
def imports(path):return [x.strip() for x in run(L/'llvm-readobj','--coff-imports',path).decode().splitlines() if x.strip().startswith(('Name:','Symbol:'))]
def symbols(path):return collections.Counter(tuple(x.split()[:2]) for x in run(L/'llvm-nm','--format=posix',path).decode().splitlines() if x.strip())
def readonly_literal(path,literal):
 b=path.read_bytes();assert b[:2]==b'\x4c\x01';sections=struct.unpack_from('<H',b,2)[0];table,count=struct.unpack_from('<II',b,8);strings=b[table+18*count:];matches=[];i=0
 while i<count:
  at=table+18*i;n=b[at:at+8];val,sec=struct.unpack_from('<Ih',b,at+8);aux=b[at+17];i+=1+aux
  if n[:4]==b'\0'*4:
   off=struct.unpack_from('<I',n,4)[0];assert 4<=off<len(strings);name=strings[off:].split(b'\0',1)[0]
  else:name=n.rstrip(b'\0')
  if not name.startswith(b'??_C@') or not 1<=sec<=sections:continue
  h=20+40*(sec-1);rawsize,rawptr=struct.unpack_from('<II',b,h+16);flags=struct.unpack_from('<I',b,h+36)[0]
  if flags&0x80000000 or val>=rawsize:continue
  if b[rawptr+val:rawptr+val+len(literal)+1]==literal+b'\0':matches.append(name.decode())
 assert len(matches)==1,(path,matches);return matches[0]
assert run('git','-C',N,'rev-parse','HEAD').decode().strip()=='112f0f4a52076a6db1f8f67c6ca7b118cc9341e9'
assert run(L/'clang','--version').decode().splitlines()[0]=='clang version 20.1.8 (https://github.com/llvm/llvm-project 87f0227cb60147a26a1eeb4fb06e3b505e9c7261)'
pins={B/'Makefile':'7615844e9a976c4bbbc35138863091a2f31daa9cf1aff5387fe7fb00825083fc',S:'a82c8fd6938f10ced16e41803e6f5908c7b1e27b7eebd46e51f3e3685a2207e6',M:'8ffcc3acd4f3feb5597661e0de998a4602bf9c51eaabc054c0f01223406322dc',R/'SDL2.lib':'683c7fdf7738f3c79865552cbe4751c030af2a4b3e19b185e0a3171eecceb505',R/'main.exe':'7e3dfe3f6124fc86ade16a3786b841816b3675f23e5ecfe67b639ba33fdf150e',R/'main.map':'26def99a9c9275c109cca431dad1b6582ed1370dc6455aa309164dec2e2bc9eb',R/'bin/default.xbe':'45c5702531a742a48e7cfb48c6ae2e3cb8276aa342e0174f82acd240ccd2f536',H/'xbox_hal_video_transfer.obj':'94f81ce4efb318a483cdfa2ef2d49acc5094b5f2336a6a312d57f51a6d92d7b4',H/'xbox_pbkit_transfer.obj':'e565558d33edd10bf8dc517bd452069eb1ff9c5804a03c81ebc351f46fa8ee0d',H/'xbox_pbgl_display_transfer.obj':'913a5b809d3f6a799cfe7e654f6f66b029e252b031b06f9578490601bbc052dd'}
assert all(sha(f)==v for f,v in pins.items());assert sha(W/'duke-work/integrated/port/platform/xbox_main.cpp')==pins[S]
assert hashlib.sha256(pe_norm(R/'main.exe')).hexdigest()=='205bda0a70685d9a903c88c600216f21968db2cb5225c17aaaecc4383c6764f0'
lines=run('make','-n','-W',S,M).decode().splitlines();cc=[shlex.split(x) for x in lines if x.startswith('nxdk-cxx ')];assert len(cc)==1
argv=cc[0];assert len(argv)==79 and argv[-1]==str(S) and '-O2' in argv and not any('DUKEMP_XBOX_PRIMARY_STACK_' in x for x in argv)
clean=[];i=0
while i<len(argv):
 x=argv[i]
 if x in ('-MD','-MP'):i+=1;continue
 if x in ('-MT','-MF'):i+=2;continue
 clean.append(x);i+=1
assert clean[clean.index('-o')+1]==str(M)
D=O/'baseline';C=O/'candidate';D.mkdir();C.mkdir()
def compile_to(where,diagnostic):
 v=clean.copy();v[v.index('-o')+1]=str(where/'xbox_main.obj');
 if diagnostic:v[v.index('-c'):v.index('-c')]=['-DDUKEMP_XBOX_PRIMARY_STACK_1536_DIAG=1']
 run(*v)
compile_to(D,False);assert norm((D/'xbox_main.obj').read_bytes())==norm(M.read_bytes())=='dcfd588cbe2d87151ca6193c81ec420a276e304e398f4be6202166229f97a026'
compile_to(C,True)
old_sym=readonly_literal(D/'xbox_main.obj',b'real main thread stack below required 2 MiB');new_sym=readonly_literal(C/'xbox_main.obj',b'real main thread stack below required diagnostic 1536 KiB')
assert old_sym=='??_C@_0CM@HPKOKFEH@real?5main?5thread?5stack?5below?5req@' and old_sym!=new_sym
old,new=symbols(D/'xbox_main.obj'),symbols(C/'xbox_main.obj');assert len(old-new)==len(new-old)==1 and next(iter(old-new))[0]==old_sym and next(iter(new-old))[0]==new_sym
assert sum((old-new).values())==sum((new-old).values())==1
lines=run('make','-n','-W',B/'src/xbox_pbgl_display.obj','main.exe').decode().splitlines();cmds=[shlex.split(x) for x in lines if x.startswith('nxdk-link ')];assert len(cmds)==1
link=cmds[0];assert len(link)==78 and link[30:33]==['-stack:2097152','-opt:noref','-opt:noicf'] and link[5]==str(B/'dual-color/owner-objects/xbox_pbkit_color_owner.obj') and link[43]==str(B/'src/xbox_pbgl_display.obj')
link[5]=str(H/'xbox_pbkit_transfer.obj');link[43]=str(H/'xbox_pbgl_display_transfer.obj');link.insert(5,str(H/'xbox_hal_video_transfer.obj'));assert len(link)==79 and link[31:34]==['-stack:2097152','-opt:noref','-opt:noicf'] and link[36]==str(M) and link[72]==str(N/'lib/SDL2.lib')
assert link[34]=='-map:'+str(B/'main.map') and link[35]=='-out:main.exe';link[72]=str(R/'SDL2.lib')
inputs={x:sha(pathlib.Path(x.removeprefix('-wholearchive:'))) for x in link[1:] if pathlib.Path(x.removeprefix('-wholearchive:')).is_absolute() and pathlib.Path(x.removeprefix('-wholearchive:')).is_file()}
def link_to(where,diagnostic):
 v=link.copy();v[34]='-map:'+str(where/'main.map');v[35]='-out:'+str(where/'main.exe');
 if diagnostic:v[36]=str(where/'xbox_main.obj');v[31]='-stack:1572864'
 run(*v);assert all(sha(pathlib.Path(x.removeprefix('-wholearchive:')))==h for x,h in inputs.items());assert all(sha(f)==h for f,h in pins.items())
link_to(D,False);assert pe_norm(D/'main.exe')==pe_norm(R/'main.exe') and mapids(D/'main.map')==mapids(R/'main.map')
link_to(C,True);old,ctors=mapids(D/'main.map');new,newctors=mapids(C/'main.map');assert newctors==ctors and len(ctors)==29 and sum(int(x[1][:-1],16)//4 for x in ctors if x[2].endswith('$m'))==198
removed,added=old-new,new-old;assert sum(removed.values())==sum(added.values())==1 and next(iter(removed))[2:]==(old_sym,'xbox_main.obj') and next(iter(added))[2:]==(new_sym,'xbox_main.obj')
assert len(imports(R/'main.exe'))==89 and imports(C/'main.exe')==imports(R/'main.exe')
def pe_info(path,mapfile,stack):
 b=path.read_bytes();h=struct.unpack_from('<I',b,0x3c)[0];assert b[h:h+4]==b'PE\0\0' and struct.unpack_from('<HH',b,h+4)==(0x14c,16);o=h+24;assert struct.unpack_from('<H',b,o)[0]==0x10b
 base=struct.unpack_from('<I',b,o+28)[0];entry=base+struct.unpack_from('<I',b,o+16)[0];matches=[ln.split() for ln in mapfile.read_text().splitlines() if '_WinMainCRTStartup ' in ln and 'pdclib:crt0.obj' in ln];assert len(matches)==1 and int(matches[0][2],16)==entry and base==0x10000 and struct.unpack_from('<II',b,o+72)==(stack,4096)
 return struct.unpack_from('<I',b,o+56)[0]
images=pe_info(D/'main.exe',D/'main.map',2097152),pe_info(C/'main.exe',C/'main.map',1572864);assert images==(5156864,5156864)
(C/'bin').mkdir();run(N/'tools/cxbe/cxbe','-OUT:'+str(C/'bin/default.xbe'),'-TITLE:Duke Nukem Manhattan Project',C/'main.exe');xb=(C/'bin/default.xbe').read_bytes();assert xb[:4]==b'XBEH' and struct.unpack_from('<I',xb,0x104)[0]==0x10000 and struct.unpack_from('<I',xb,0x11c)[0]==16 and struct.unpack_from('<I',xb,0x130)[0]==1572864
result={'kind':'isolated combined 720 diagnostic; no production promotion or native proof','stack_reserve_before':2097152,'stack_reserve_after':1572864,'mapped_image_bytes':images[1],'ctor_slots':198,'kernel_imports':88,'candidate_obj_norm':norm((C/'xbox_main.obj').read_bytes()),'old_guard_symbol':old_sym,'new_guard_symbol':new_sym,'candidate_xbe_sha256':sha(C/'bin/default.xbe')};(O/'trial.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
