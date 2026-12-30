#!/usr/bin/env python3
"""Compare actual pinned baseline and corrected global symbols, optionally verify one new link owner."""
import argparse, hashlib, re, subprocess
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('llvm_nm');p.add_argument('baseline',type=Path);p.add_argument('candidate',type=Path);p.add_argument('map',nargs='?',type=Path);a=p.parse_args()
def symbols(o):
    result={}
    for line in subprocess.check_output([a.llvm_nm,'-g',str(o)],text=True).splitlines():
        fields=line.split()
        if len(fields)<2:raise ValueError('unexpected symbol row')
        kind,name=fields[-2:]
        if name in result:raise ValueError('duplicate symbol '+name)
        result[name]=kind
    return result
base=symbols(a.baseline);cand=symbols(a.candidate)
assert base==cand and len(base)==39 and sum(kind=='T' for kind in base.values())==23 and sum(kind=='U' for kind in base.values())==16,'global symbol census mismatch'
for path in (a.baseline,a.candidate):
    b=bytearray(path.read_bytes());assert b[:2]==b'\x4c\x01';b[4:8]=bytes(4)
    print(path.name,'normalized COFF sha256',hashlib.sha256(b).hexdigest())
if a.map:
    rows=a.map.read_text().splitlines();owners={}
    for name,kind in cand.items():
        if kind!='T':continue
        hits=[r for r in rows if re.match(r'^\s*[0-9a-fA-F]{4}:[0-9a-fA-F]{8}\s+'+re.escape(name)+r'\s+',r)]
        assert len(hits)==1 and hits[0].split()[-1]==a.candidate.name,'map owner mismatch '+name
        owners[name]=hits[0]
    assert not any('libpbgl:texture.obj' in r for r in rows),'original archive texture member extracted'
    print('PASS actual link: all',len(owners),'PBGL texture public code symbols exclusively',a.candidate.name)
else:print('PASS exact 39-global census: 23 defined, 16 unresolved original dependencies')
