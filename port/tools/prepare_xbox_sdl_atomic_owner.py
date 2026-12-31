#!/usr/bin/env python3
"""Exact pinned SDL Xbox atomic TU; select upstream direct x86 atomics only."""
import argparse,hashlib,pathlib,subprocess,os,re
SDK='112f0f4a52076a6db1f8f67c6ca7b118cc9341e9'
SRC='6f54a70806f6b565d726a048d4e247b7e21e8c5b841d65b9cd1a749e4cf52ac1'
NAMES={'_SDL_'+v for v in ('AtomicAdd','AtomicCAS','AtomicCASPtr','AtomicGet','AtomicGetPtr','AtomicSet','AtomicSetPtr','MemoryBarrierAcquireFunction','MemoryBarrierReleaseFunction')}
def call(a):return subprocess.check_output(a,text=True)
p=argparse.ArgumentParser();p.add_argument('--nxdk',type=pathlib.Path);p.add_argument('--llvm',type=pathlib.Path);p.add_argument('--output',type=pathlib.Path);p.add_argument('--baseline',action='store_true');p.add_argument('--map',type=pathlib.Path);p.add_argument('--owner',default='xbox_sdl_atomic.obj');a=p.parse_args()
if a.map:
 rows=[x.split() for x in a.map.read_text().splitlines()];
 for name in NAMES:
  hits=[r[-1] for r in rows if len(r)>=4 and r[1]==name]
  if hits!=[a.owner]:raise SystemExit(f'wrong linked actual atomic owner {name}: {hits}')
 print('PASS all 9 original SDL atomics one explicit owner');raise SystemExit(0)
if not a.nxdk or not a.llvm or not a.output or a.output.exists():raise SystemExit('required exact SDK, LLVM, fresh output')
n=a.nxdk.resolve();l=a.llvm.resolve();s=n/'lib/sdl/SDL2/src/atomic/SDL_atomic.c';assert call(['git','-C',str(n),'rev-parse','HEAD']).strip()==SDK
assert hashlib.sha256(s.read_bytes()).hexdigest()==SRC
cmd=[str(n/'bin/nxdk-cc'),'-std=gnu11','-O2','-fno-addrsig','-I'+str(n/'lib/sdl/SDL2/include'),'-I'+str(s.parent)]
if not a.baseline:cmd+=['-DHAVE_GCC_ATOMICS=1']
env=dict(os.environ,NXDK_DIR=str(n),PATH=str(l)+':'+str(n/'bin')+':'+os.environ['PATH']);subprocess.run(cmd+['-c','-o',str(a.output),str(s)],env=env,check=True)
nm=str(l/'llvm-nm');o=str(a.output);defs={v[2] for line in call([nm,'-g','--defined-only',o]).splitlines() if len(v:=line.split())==3 and v[1]=='T'};assert defs==NAMES,defs
if not a.baseline:
 assert not call([nm,'-u',o]).strip();assert '_locks' not in call([nm,'-a',o]);dis=call([str(l/'llvm-objdump'),'-d',o]);assert len(re.findall(r'\bcmpxchgl\b',dis))==2 and len(re.findall(r'\bxaddl\b',dis))==1 and len(re.findall(r'\bxchgl\b',dis))==2 and dis.count('\tlock')==3
print('PASS exact 9 original public SDL atomics; '+('baseline SDK hash-lock' if a.baseline else 'native x86 lock cmpxchg/xadd and xchg, no hashed lock owner'))
