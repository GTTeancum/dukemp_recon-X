#!/usr/bin/env python3
import argparse,hashlib,os,re,struct,subprocess
from pathlib import Path
PIN='112f0f4a52076a6db1f8f67c6ca7b118cc9341e9'
SRC_SHA='2671f19838010ef0d1bce228dd6157e1d287ae453f25077d20a8eb585c3fee7c'
WRAP_SHA='e84fbcfe24ad21754390e563cbe535fb4f171afd5414f70fd715d462c3035fed'
BASE='aeacf7662080317f4835d5565909ff84e98f8649d2d2f766b1b01039f84aa93e'
ALIGN16='ded00f96507d455ddc0e5dec7c0daef0694bc3094fc99fe5fd529827a6d01b12'
FAMILY=set('_aligned_alloc _calloc _dlbulk_free _dlindependent_calloc _dlindependent_comalloc _dlmallinfo _dlmalloc_footprint _dlmalloc_footprint_limit _dlmalloc_max_footprint _dlmalloc_set_footprint_limit _dlmalloc_stats _dlmalloc_trim _dlmalloc_usable_size _dlmallopt _dlposix_memalign _dlpvalloc _dlrealloc_in_place _dlvalloc _free _malloc _realloc'.split())
def req(ok,msg):
    if not ok:raise SystemExit(msg)
def sha(b):return hashlib.sha256(b).hexdigest()
def norm(b):
    req(len(b)==34388 and struct.unpack_from('<H',b,0)[0]==0x14c,'unexpected allocator COFF')
    return sha(b[:4]+bytes(4)+b[8:])
def mapcheck(p,owner='xbox_pdclib_malloc.obj'):
    found={};text=p.read_text(errors='strict')
    for line in text.splitlines():
        m=re.match(r'^\s+0001:[0-9a-fA-F]+\s+(\S+)\s+[0-9a-fA-F]{16}\s+(\S+)\s*$',line)
        if m and m[1] in FAMILY:
            req(m[1] not in found,'duplicate allocator family definition: '+m[1]);found[m[1]]=m[2]
    req(set(found)==FAMILY and all(Path(v).name==owner for v in found.values()),'allocator family not wholly owned by explicit aligned TU')
    req('pdclib:malloc.obj' not in text,'original allocator archive member present')
    print('actual link map: all 21 allocator functions one explicit owner; original archive member absent')
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--nxdk',type=Path);ap.add_argument('--llvm',type=Path);ap.add_argument('--output',type=Path);ap.add_argument('--map',type=Path);ap.add_argument('--alignment',type=int,choices=(8,16),default=16);a=ap.parse_args()
    if a.map:
        req(a.nxdk is a.llvm is a.output is None,'map mode is separate');mapcheck(a.map);return
    req(a.nxdk is not None and a.llvm is not None and a.output is not None,'provide --nxdk --llvm --output')
    r=a.nxdk.resolve(strict=True);l=a.llvm.resolve(strict=True);s=r/'lib/pdclib/functions/_dlmalloc/malloc.c';wrapper=r/'bin/nxdk-cc'
    req(subprocess.check_output(['git','-C',str(r),'rev-parse','HEAD'],text=True).strip()==PIN,'NXDK pin')
    req(sha(s.read_bytes())==SRC_SHA and sha(wrapper.read_bytes())==WRAP_SHA,'allocator source/wrapper mismatch')
    req(subprocess.check_output([str(l/'clang'),'--version'],text=True).splitlines()[0].startswith('clang version 20.1.8 '),'LLVM pin')
    req(norm((s.parent/'malloc.obj').read_bytes())==BASE,'SDK original object not exact baseline')
    env=os.environ.copy();env['NXDK_DIR']=str(r);env['PATH']=str(l)+':'+str(r/'bin')+':'+env['PATH']
    flags=[] if a.alignment==8 else ['-DMALLOC_ALIGNMENT=16']
    obj=subprocess.check_output([str(wrapper),*flags,'-c','-o','-',str(s)],env=env)
    req(norm(obj)==(BASE if a.alignment==8 else ALIGN16),'allocator compiled object identity')
    nm=subprocess.check_output([str(l/'llvm-nm'),'--defined-only','--extern-only','-'],input=obj).decode().splitlines()
    req(len(nm)==24 and set(x.split()[-1] for x in nm if x.split()[1]=='T')==FAMILY,'allocator export set')
    with a.output.open('xb') as f:f.write(obj)
    print('exact allocator owner:',a.alignment,'bytes',len(obj),'normalized',norm(obj),'raw',sha(obj),'21 functions')
if __name__=='__main__':main()
