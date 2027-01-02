#!/usr/bin/env python3
"""Detached exact size trial for selected pinned SDK C objects.

Ordinary stock480 or explicitly selected, previously qualified 720 HAL trial.

No SDK/source edit, dependency removal, or runtime/production policy change.
All ordinary assertions remain at the original level. No game data staged.
"""
import argparse, collections, hashlib, json, os, pathlib, re, shlex, struct, subprocess

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--workspace',type=pathlib.Path,required=True)
p.add_argument('--out',type=pathlib.Path,required=True)
p.add_argument('--profile',choices=('stock480','720hal-r3'),default='stock480')
a=p.parse_args()
if not __debug__:raise SystemExit('HOLD: exact verifier requires assertions')
W=a.workspace.resolve(strict=True); O=a.out.resolve();assert O.is_relative_to(W) and not O.exists();O.mkdir()
N=W/'lij-private/toolchain/nxdk-112f0f4a';L=W/'lij-private/toolchain/llvm/LLVM-20.1.8-Linux-X64/bin';B=W/('duke-work/recovered3-game-480' if a.profile=='stock480' else 'duke-work/recovered3-game-hd-thumbnail');P=W/'duke-private/deps/pbgl';srcroot=N/'lib/sdl/SDL2/src';lib=N/'lib/SDL2.lib'
env=dict(os.environ,NXDK_DIR=str(N),PBGL_DIR=str(P),PATH=str(L)+':'+str(N/'bin')+':'+os.environ['PATH'])
def run(*argv,cwd=N):return subprocess.check_output([str(x) for x in argv],env=env,cwd=cwd)
def hashb(b):return hashlib.sha256(b).hexdigest()
def sha(f):return hashb(f.read_bytes())
def norm(b):assert b[:2]==b'\x4c\x01';return hashb(b[:4]+b'\0'*4+b[8:])
def list_member(lib):return run(L/'llvm-ar','t',lib).decode().splitlines()
def member(lib,name):return run(L/'llvm-ar','p',lib,name)
def public_symbols(obj):return collections.Counter(tuple(x.split()[:2]) for x in run(L/'llvm-nm','--extern-only','--format=posix',obj).decode().splitlines() if x.strip())
def text_size(b):
 assert b[:2]==b'\x4c\x01';n=struct.unpack_from('<H',b,2)[0];sz=0
 for i in range(n):
  at=20+40*i;name=b[at:at+8].rstrip(b'\0');raw=struct.unpack_from('<I',b,at+16)[0]
  if name==b'.text':sz+=raw
 return sz
assert run('git','-C',N,'rev-parse','HEAD').decode().strip()=='112f0f4a52076a6db1f8f67c6ca7b118cc9341e9'
assert run(L/'clang','--version').decode().splitlines()[0]=='clang version 20.1.8 (https://github.com/llvm/llvm-project 87f0227cb60147a26a1eeb4fb06e3b505e9c7261)'
assert sha(lib)=='ea46d0e21e888a4c23c3e0183c60c4c49b9fe760b2f4fec75de02f42744b4731'
if a.profile=='stock480':
 assert sha(B/'Makefile')=='28d75a38179988ac1bb7edc27a73d892237bcbd3b7d270947d2e805cf8541521'
 assert sha(B/'main.exe')=='54371361d5322a2ed02ee736d74c77dfc9c9d5fe107727b8bfb4dbcac06d5ff2'
 assert sha(B/'main.map')=='2d626d027ba17d323c84353e951c5b2833b2bfa3925358055b0a2e5986ed7076'
 assert sha(B/'bin/default.xbe')=='ade82fc70fc7b05285367dcdf26db1ae6e909d103a59c793f8381eee4141c61e'
 reference=B;identities=32311;expected_images=(5386240,5152768)
else:
 assert sha(B/'Makefile')=='7615844e9a976c4bbbc35138863091a2f31daa9cf1aff5387fe7fb00825083fc'
 assert sha(B/'main.exe')=='4dfcfe2324951b6344755411331ddf8b7e4919e9241a4d778c618525b810f762'
 assert sha(B/'main.map')=='0d3e6d983f81dda938d744c9f40159ab820569ce5350aa3f745bc33b22883f1a'
 assert sha(B/'bin/default.xbe')=='0d940e09f2454547a34e9f7364e2570a7258b33bee28856141a68eda2a56d350'
 reference=W/'duke-private/hal-surface-game-trial-r3';identities=32332;expected_images=(5390336,5156864)
 assert sha(reference/'main.exe')=='f59d6ace509ce3ee8f3b7c3819abba33b1150b86b63d76b55591fd3f500e5b1b'
 assert sha(reference/'main.map')=='b7402e261f807e7480f7883ae3430aad1555ae62365a0cee24070447c72e8e31'
 assert sha(reference/'bin/default.xbe')=='77fc932530935f1939404511fcc55ca93456fd8e912996a4c79530624feb115e'
 for name,digest in (('xbox_hal_video_transfer.obj','94f81ce4efb318a483cdfa2ef2d49acc5094b5f2336a6a312d57f51a6d92d7b4'),('xbox_pbkit_transfer.obj','e565558d33edd10bf8dc517bd452069eb1ff9c5804a03c81ebc351f46fa8ee0d'),('xbox_pbgl_display_transfer.obj','913a5b809d3f6a799cfe7e654f6f66b029e252b031b06f9578490601bbc052dd')):
  assert sha(reference/name)==digest
manifest=pathlib.Path(__file__).with_name('xbox_sdl_video_size_trial.tsv')
rows=[x.split() for x in manifest.read_text().splitlines() if x and not x.startswith('#')]
assert len(rows)==23 and len({x[0] for x in rows})==23
assert all(len(x)==5 and x[0].startswith(('video/','render/')) and 'events' not in x[0].lower() and pathlib.PurePosixPath(x[0]).suffix=='.obj' and '..' not in pathlib.PurePosixPath(x[0]).parts for x in rows)
assert sum(int(x[3])-int(x[4]) for x in rows)==234773
names=list_member(lib);assert len(names)==106 and len({pathlib.Path(x).name for x in names})==106
old={name:member(lib,name) for name in names};assert all(pathlib.Path(x).is_relative_to(srcroot) and pathlib.Path(x).read_bytes()==old[x] for x in names)
# llvm-lib's input traversal reverses archive order for this exact SDK.
# Rebuilding the baseline from the reverse actual ordered list must
# exactly reproduce the original entire archive, not just its payloads.
base=O/'baseline'/'SDL2.lib';base.parent.mkdir();run(N/'bin/nxdk-lib','-out:'+str(base),*reversed(names));assert base.read_bytes()==lib.read_bytes()
print('PASS exact complete baseline archive replay, 106 members',flush=True)
replacements={};checks=[]
for rel,baseline_sha,candidate_sha,old_text,new_text in rows:
 obj=srcroot/rel;src=obj.with_suffix('.c');name=str(obj);assert name in old
 assert norm(old[name])==baseline_sha and text_size(old[name])==int(old_text)
 lines=run('make','--no-print-directory','-n','-C',N,'NXDK_ONLY=y','NXDK_USB_ENABLE_HID=y','-W',src,obj).decode().splitlines()
 cmds=[shlex.split(x) for x in lines if x.startswith('nxdk-cc ')];assert len(cmds)==1
 argv=cmds[0];assert argv[-1]==str(src) and argv.count('-o')==1 and not any(re.fullmatch(r'-O.*',x) or 'SDL_ASSERT_LEVEL' in x for x in argv)
 clean=[];i=0
 while i<len(argv):
  x=argv[i]
  if x in ('-MD','-MP'):i+=1;continue
  if x in ('-MT','-MF'):i+=2;continue
  clean.append(x);i+=1
 assert clean[clean.index('-o')+1]==str(obj)
 def compile_to(path,opt):
  path.parent.mkdir(parents=True,exist_ok=True);v=clean.copy();v[v.index('-o')+1]=str(path);v[v.index('-c'):v.index('-c')]=[opt,'-DSDL_ASSERT_LEVEL=2'];run(*v)
 replay=O/'baseline-objects'/rel;changed=O/'candidate-objects'/rel
 compile_to(replay,'-O0');assert norm(replay.read_bytes())==baseline_sha
 compile_to(changed,'-Oz');z=changed.read_bytes();assert norm(z)==candidate_sha and text_size(z)==int(new_text)
 assert public_symbols(replay)==public_symbols(changed),(rel,'external symbol/import mismatch')
 replacements[name]=str(changed);checks.append({'member':rel,'old_norm':baseline_sha,'new_norm':candidate_sha,'old_text':int(old_text),'new_text':int(new_text)})
 print('PASS',rel,old_text,new_text,flush=True)
candidate=O/'candidate'/'SDL2.lib';candidate.parent.mkdir();expected=[replacements.get(x,x) for x in names]
run(N/'bin/nxdk-lib','-out:'+str(candidate),*reversed(expected));assert list_member(candidate)==expected
for orig,cur in zip(names,expected):assert member(candidate,cur)==(pathlib.Path(cur).read_bytes() if orig in replacements else old[orig])
assert sha(lib)=='ea46d0e21e888a4c23c3e0183c60c4c49b9fe760b2f4fec75de02f42744b4731' and all(pathlib.Path(x).read_bytes()==old[x] for x in names)
print('PASS 23 candidate members; 83 original archive payloads unchanged in exact order',flush=True)
# Do not change original link flags, any other link input, or original code.
trigger=B/'src'/('xbox_main.obj' if a.profile=='stock480' else 'xbox_pbgl_display.obj')
lines=run('make','-n','-W',trigger,'main.exe',cwd=B).decode().splitlines();cmds=[shlex.split(x) for x in lines if x.startswith('nxdk-link ')];assert len(cmds)==1
link=cmds[0]
if a.profile=='stock480':
 assert len(link)==75 and link[27:30]==['-stack:2097152','-opt:noref','-opt:noicf'];mi,oi,li=30,31,68
else:
 assert len(link)==78 and link[30:33]==['-stack:2097152','-opt:noref','-opt:noicf'] and link[5]==str(B/'dual-color/owner-objects/xbox_pbkit_color_owner.obj') and link[43]==str(B/'src/xbox_pbgl_display.obj')
 link[5]=str(reference/'xbox_pbkit_transfer.obj');link[43]=str(reference/'xbox_pbgl_display_transfer.obj');link.insert(5,str(reference/'xbox_hal_video_transfer.obj'))
 assert len(link)==79 and link[31:34]==['-stack:2097152','-opt:noref','-opt:noicf'];mi,oi,li=34,35,72
assert link[mi]=='-map:'+str(B/'main.map') and link[oi]=='-out:main.exe' and link[li]==str(lib)
inputs={x:sha(pathlib.Path(x.removeprefix('-wholearchive:'))) for x in link[1:] if pathlib.Path(x.removeprefix('-wholearchive:')).is_absolute() and pathlib.Path(x.removeprefix('-wholearchive:')).is_file()}
def build_link(arc,where):
 v=link.copy();v[mi]='-map:'+str(where/'main.map');v[oi]='-out:'+str(where/'main.exe');v[li]=str(arc);run(*v,cwd=B)
 assert all(sha(pathlib.Path(x.removeprefix('-wholearchive:')))==h for x,h in inputs.items())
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
original,ctors=mapids(reference/'main.map');assert len(original)==identities and len(ctors)==29 and sum(int(x[1][:-1],16)//4 for x in ctors if x[2].endswith('$m'))==198
build_link(base,base.parent);assert pe_norm(base.parent/'main.exe')==pe_norm(reference/'main.exe') and mapids(base.parent/'main.map')==(original,ctors)
print('PASS exact baseline PE timestamp-only and symbol/constructor identity replay',flush=True)
build_link(candidate,candidate.parent);new,newctors=mapids(candidate.parent/'main.map');assert newctors==ctors
changed_owners={'SDL2:'+pathlib.Path(x).name for x in replacements}
assert all(any(k[-1]==owner for k in original) for owner in changed_owners)
assert {k[-1] for k in original}=={k[-1] for k in new}
assert collections.Counter({k:v for k,v in original.items() if k[0]=='public' or k[-1] not in changed_owners})==collections.Counter({k:v for k,v in new.items() if k[0]=='public' or k[-1] not in changed_owners})
assert len(imports(reference/'main.exe'))==89 and imports(candidate.parent/'main.exe')==imports(reference/'main.exe')
def pe_info(path,mapfile):
 b=path.read_bytes();h=struct.unpack_from('<I',b,0x3c)[0];assert b[h:h+4]==b'PE\0\0' and struct.unpack_from('<HH',b,h+4)==(0x14c,16)
 o=h+24;assert struct.unpack_from('<H',b,o)[0]==0x10b
 base=struct.unpack_from('<I',b,o+28)[0];stack=struct.unpack_from('<II',b,o+72);entry=base+struct.unpack_from('<I',b,o+16)[0]
 matches=[ln.split() for ln in mapfile.read_text().splitlines() if '_WinMainCRTStartup ' in ln and 'pdclib:crt0.obj' in ln]
 assert len(matches)==1 and int(matches[0][2],16)==entry and base==0x10000 and stack==(2097152,4096)
 return struct.unpack_from('<I',b,o+56)[0]
old_image=pe_info(reference/'main.exe',reference/'main.map');candidate_image=pe_info(candidate.parent/'main.exe',candidate.parent/'main.map')
assert (old_image,candidate_image)==expected_images
(C:=candidate.parent/'bin').mkdir();run(N/'tools/cxbe/cxbe','-OUT:'+str(C/'default.xbe'),'-TITLE:Duke Nukem Manhattan Project',candidate.parent/'main.exe')
xb=(C/'default.xbe').read_bytes();assert xb[:4]==b'XBEH' and struct.unpack_from('<I',xb,0x104)[0]==0x10000 and struct.unpack_from('<I',xb,0x11c)[0]==16 and struct.unpack_from('<I',xb,0x130)[0]==2097152
result={'kind':'detached SDK video/render code-size trial, no production promotion or native RAM claim','members':checks,'profile':a.profile,'baseline_pe_bytes':(reference/'main.exe').stat().st_size,'candidate_pe_bytes':(candidate.parent/'main.exe').stat().st_size,'baseline_mapped_image_bytes':old_image,'candidate_mapped_image_bytes':candidate_image,'baseline_xbe_bytes':(reference/'bin/default.xbe').stat().st_size,'candidate_xbe_bytes':len(xb),'candidate_xbe_sha256':sha(C/'default.xbe')}
(O/'trial.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:v for k,v in result.items() if k!='members'}),flush=True)
