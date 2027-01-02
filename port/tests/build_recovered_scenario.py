"""Isolated original-supported -map diagnostic. No game-state modifications."""
import argparse, collections, hashlib, json, os, pathlib, re, shlex, shutil, struct, subprocess
if not __debug__:
    raise SystemExit("HOLD: scenario build verification requires assertions; do not use -O")
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("map")
parser.add_argument("--workspace",type=pathlib.Path,default=pathlib.Path.cwd())
parser.add_argument("--profile",choices=("recovered2","recovered3","recovered3-hd"),default="recovered2")
options=parser.parse_args()
root=options.workspace.resolve(strict=True)
# Independently qualified ordinary entry baselines; strict exact pins
# are separate and the existing recovered2 behavior remains the default.
profiles={
 'recovered2':('duke-private/recovered2-game-pinned-display','duke-private/recovered2-game-pinned-display/disc',
 '0bcaa75ec269902c0bed1798c354aa0c0590140b86f20fa61c0269202703c69c',
 '1eeb4b70daf9b64fba0c8c04e621d9ff6f9d6c583ca11db9b363a6e9443bdc12',
 '601382438ed435d65ac3bc452d4a40f768aa4df5c9be1d9e1121138d6df0a55d',
 'ecbd7d00978ca6de195681124d0e219b2c8009abacc321d5429e018f0c6ee783',32248),
 'recovered3':('duke-work/recovered3-game-480','duke-private/xemu/recovered3-normal-graffiti/disc',
 '28d75a38179988ac1bb7edc27a73d892237bcbd3b7d270947d2e805cf8541521',
 '54371361d5322a2ed02ee736d74c77dfc9c9d5fe107727b8bfb4dbcac06d5ff2',
 'ade82fc70fc7b05285367dcdf26db1ae6e909d103a59c793f8381eee4141c61e',
 '2d626d027ba17d323c84353e951c5b2833b2bfa3925358055b0a2e5986ed7076',32311),
 'recovered3-hd':('duke-work/recovered3-game-hd-thumbnail','duke-private/xemu/recovered3-hd-thumbnail-config-r1/disc',
 '7615844e9a976c4bbbc35138863091a2f31daa9cf1aff5387fe7fb00825083fc',
 '4dfcfe2324951b6344755411331ddf8b7e4919e9241a4d778c618525b810f762',
 '0d940e09f2454547a34e9f7364e2570a7258b33bee28856141a68eda2a56d350',
 '0d3e6d983f81dda938d744c9f40159ab820569ce5350aa3f745bc33b22883f1a',32318),
}
base_path,disc_path,make_sha,pe_sha,xbe_sha,map_sha,symbol_count=profiles[options.profile]
O=root/base_path;D=root/disc_path
N=root/'lij-private/toolchain/nxdk-112f0f4a'
L=root/'lij-private/toolchain/llvm/LLVM-20.1.8-Linux-X64/bin'
name=options.map; assert re.fullmatch(r'[a-z0-9_]{1,64}',name)
d=root/'duke-private'/(options.profile+'-scenario-'+name)
assert not d.exists(); (d/'src').mkdir(parents=True); (d/'bin').mkdir()
env=dict(os.environ,NXDK_DIR=str(N),PATH=str(L)+':'+str(N/'bin')+':'+os.environ['PATH'])
if options.profile in ('recovered3','recovered3-hd'):env['PBGL_DIR']=str(root/'duke-private/deps/pbgl')
def run(args, **kw):return subprocess.run(args,cwd=O,env=env,check=True,**kw)
def sha(p):return hashlib.sha256(pathlib.Path(p).read_bytes()).hexdigest()
def norm(p):
 b=bytearray(pathlib.Path(p).read_bytes());assert b[:2]==b'\x4c\x01'; b[4:8]=b'\0'*4;return hashlib.sha256(b).hexdigest()
def dry(target,what,cmd):
 t=run(['make','-n','-W',str(what),str(target)],capture_output=True,text=True).stdout
 lines=[shlex.split(s) for s in t.splitlines() if s.startswith(cmd+' ')]
 assert len(lines)==1,(cmd,len(lines));return lines[0]
def nm(p):
 o=run([str(L/'llvm-nm'),'--format=posix',str(p)],capture_output=True,text=True).stdout
 return collections.Counter(tuple(x.split()[:2]) for x in o.splitlines() if x.strip())
def mapids(p):
 lines=pathlib.Path(p).read_text().splitlines(); kind='public'; out=collections.Counter();ctors=[]
 for x in lines:
  if x.strip()=='Static symbols':kind='static'
  w=x.split()
  if len(w)==4 and re.fullmatch(r'[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}',w[0]) and re.fullmatch(r'[0-9A-Fa-f]{16}',w[2]):
   out[(kind,w[0][:4],w[1],w[-1])]+=1
  elif len(w)==4 and re.fullmatch(r'[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}',w[0]) and re.fullmatch(r'[0-9A-Fa-f]{8}H',w[1]) and w[2].startswith('ctor_'):
   ctors.append((w[0][:4],w[1],w[2],w[3]))
 return out,ctors
src=O/'src/xbox_main.cpp'; orig=O/'src/xbox_main.obj'
assert run(['git','-C',str(N),'rev-parse','HEAD'],capture_output=True,text=True).stdout.strip()=='112f0f4a52076a6db1f8f67c6ca7b118cc9341e9'
assert run([str(L/'clang'),'--version'],capture_output=True,text=True).stdout.splitlines()[0]=='clang version 20.1.8 (https://github.com/llvm/llvm-project 87f0227cb60147a26a1eeb4fb06e3b505e9c7261)'
if options.profile=='recovered3-hd':
 assert run(['git','-C',env['PBGL_DIR'],'rev-parse','HEAD'],capture_output=True,text=True).stdout.strip()=='017ab17c4530bf3e2ad446a50de9b18ea6011548'
assert sha(O/'Makefile')==make_sha
assert sha(O/'main.exe')==pe_sha
assert sha(src)=='a82c8fd6938f10ced16e41803e6f5908c7b1e27b7eebd46e51f3e3685a2207e6'
assert sha(O/'bin/default.xbe')==xbe_sha
assert sha(O/'main.map')==map_sha
args=dry(orig,src,'nxdk-cxx'); assert args[-1]==str(src)
base=[];i=0
while i<len(args):
 a=args[i]
 if a in ('-MD','-MP'):i+=1;continue
 if a in ('-MT','-MF'):i+=2;continue
 if a=='-o':assert args[i+1]==str(orig);base+=['-o',str(d/'baseline.obj')];i+=2;continue
 base.append(a);i+=1
assert not any('DIAGNOSTIC_MAP' in x or 'NOSOUND' in x for x in base)
run(base)
assert norm(d/'baseline.obj')==norm(orig)=='dcfd588cbe2d87151ca6193c81ec420a276e304e398f4be6202166229f97a026'
newobj=d/'src/xbox_main.obj'
cand=base.copy();cand[cand.index('-o')+1]=str(newobj);cand.insert(cand.index('-c'),f'-DDUKEMP_XBOX_DIAGNOSTIC_MAP="{name}"')
run(cand)
literal='??_C@_0CC@FKIOPNJJ@explicit?5original?5?9map?5diagnosti@'
a,b=nm(orig),nm(newobj)
assert b-a==collections.Counter({(literal,'R'):1}) and not a-b,(b-a,a-b)
print('COFF baseline',norm(orig),'candidate',norm(newobj),'sole added literal',flush=True)
link=dry('main.exe',orig,'nxdk-link')
# Exact profile-specific link shape; HD has three additional pinned
# inputs before the stack/map/output/entry arguments.
link_length,stack_index={'recovered2':(75,27),'recovered3':(75,27),
                         'recovered3-hd':(78,30)}[options.profile]
assert len(link)==link_length and link[stack_index:stack_index+6]==['-stack:2097152','-opt:noref','-opt:noicf','-map:'+str(O/'main.map'),'-out:main.exe',str(orig)],link[stack_index:stack_index+6]
def hashed_inputs(args):
 files=[]
 for x in args[1:]:
  y=x.removeprefix('-wholearchive:')
  if pathlib.Path(y).is_file():files.append((y,sha(y)))
 return files
pre=hashed_inputs(link)
if options.profile=='recovered3-hd':
 # Pin all 71 ordered inputs independently of the checkout's absolute path.
 ordered=[(str(pathlib.Path(p).relative_to(root)),h) for p,h in pre]
 assert len(ordered)==71
 assert hashlib.sha256(json.dumps(ordered,separators=(',',':')).encode()).hexdigest()=='f485ed00afe86e501d5c803b17433bc261433daa8d9b782148076bbceef96fa8'
map_index,out_index,entry_index=stack_index+3,stack_index+4,stack_index+5
newlink=link.copy();newlink[map_index]='-map:'+str(d/'main.map');newlink[out_index]='-out:'+str(d/'main.exe');newlink[entry_index]=str(newobj)
assert [(i,x) for i,x in enumerate(link) if x!=newlink[i]]==[(map_index,link[map_index]),(out_index,link[out_index]),(entry_index,link[entry_index])]
run(newlink)
assert hashed_inputs(link)==pre
oldids,oldctors=mapids(O/'main.map');newids,newctors=mapids(d/'main.map')
assert len(oldids)==symbol_count and oldctors==newctors and len(oldctors)==29
assert sum(int(x[1][:-1],16)//4 for x in oldctors if x[2].endswith('$m'))==198
assert newids-oldids==collections.Counter({('public','0002',literal,'xbox_main.obj'):1}) and not oldids-newids,(newids-oldids,oldids-newids)
assert any(x[2]=='_WinMainCRTStartup' and x[-1]=='pdclib:crt0.obj' for x in oldids)
assert any(x[2]=='_main' and x[-1]=='xbox_main.obj' for x in oldids)
def pe_info(p):
 b=p.read_bytes();h=struct.unpack_from('<I',b,0x3c)[0];assert b[h:h+4]==b'PE\0\0'
 assert struct.unpack_from('<HH',b,h+4)==(0x14c,16)
 o=h+24; assert struct.unpack_from('<H',b,o)[0]==0x10b
 return struct.unpack_from('<I',b,o+28)[0],struct.unpack_from('<II',b,o+72)
assert pe_info(d/'main.exe')==pe_info(O/'main.exe')==(0x10000,(2097152,4096))
def pe_entry(p,mapfile):
 b=p.read_bytes();h=struct.unpack_from('<I',b,0x3c)[0];v=0x10000+struct.unpack_from('<I',b,h+24+16)[0]
 rows=[x.split() for x in mapfile.read_text().splitlines() if '_WinMainCRTStartup ' in x and 'pdclib:crt0.obj' in x]
 assert len(rows)==1 and int(rows[0][2],16)==v
 return v
pe_entry(O/'main.exe',O/'main.map');pe_entry(d/'main.exe',d/'main.map')
def imports(p):
 return [v.strip() for v in run([str(L/'llvm-readobj'),'--coff-imports',str(p)],capture_output=True,text=True).stdout.splitlines() if v.strip().startswith(('Name:','Symbol:'))]
oldimports=imports(O/'main.exe');assert len(oldimports)==89 and imports(d/'main.exe')==oldimports
print('PASS identical 88 original kernel imports, CRT entry owner and 198 constructor pointers',flush=True)
run([str(N/'tools/cxbe/cxbe'),'-OUT:'+str(d/'bin/default.xbe'),'-TITLE:Duke Nukem Manhattan Project',str(d/'main.exe')])
b=(d/'bin/default.xbe').read_bytes()
assert b[:4]==b'XBEH' and struct.unpack_from('<I',b,0x104)[0]==0x10000 and struct.unpack_from('<I',b,0x11c)[0]==16 and struct.unpack_from('<I',b,0x130)[0]==2097152
# Make a private exact disc copy. The user-provided data remains private,
# never staged in a source checkout. Only change the candidate XBE.
shutil.copytree(D,d/'disc',copy_function=shutil.copy2)
assert sha(d/'disc/default.xbe')==sha(D/'default.xbe')==sha(O/'bin/default.xbe')
(d/'disc/default.xbe').unlink();shutil.copy2(d/'bin/default.xbe',d/'disc/default.xbe')
origfiles=sorted(p.relative_to(D) for p in (D).rglob('*') if p.is_file())
newfiles=sorted(p.relative_to(d/'disc') for p in (d/'disc').rglob('*') if p.is_file())
assert origfiles==newfiles and all(sha(D/p)==sha(d/'disc'/p) for p in origfiles if str(p)!='default.xbe')
run([str(N/'tools/extract-xiso/build/extract-xiso'),'-c',str(d/'disc'),str(d/'game.iso')])
manifest={'kind':'original supported -map fresh diagnostic; never campaign continuity','map':name,'normal_entry_source_sha':sha(src),'normal_obj_norm':norm(orig),'candidate_obj_norm':norm(newobj),'original_link_inputs':pre,'original_symbol_identities':len(oldids),'candidate_symbol_identities':len(newids),'ctor_segments':len(oldctors),'stack_reserve':2097152,'game_xbe_sha256':sha(d/'bin/default.xbe'),'iso_sha256':sha(d/'game.iso'),'disc_files':len(origfiles)}
(d/'scenario-build.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(json.dumps({k:v for k,v in manifest.items() if k!='original_link_inputs'},indent=2),flush=True)
