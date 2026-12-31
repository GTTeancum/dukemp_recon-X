#!/usr/bin/env python3
"""Generate a detached fixture from pinned original list and flush bodies."""
import hashlib
import pathlib
import sys
def extract(path,start,end,expect):
    data=path.read_bytes()
    assert data.count(start)==1
    a=data.index(start);b=data.index(end,a)
    out=data[a:b]
    assert hashlib.sha256(out).hexdigest()==expect,(path,len(out))
    return out
p=pathlib.Path(__file__).resolve().parent
root=p.parents[2]
if len(sys.argv)!=3 or sys.argv[1] not in ('0','1'):
    raise SystemExit('usage: prepare_fixture.py 0|1 NEW_CPP')
dest=pathlib.Path(sys.argv[2])
if dest.exists():raise SystemExit('output already exists')
l=root/'src/p3shared/vlist.cpp';s=root/'src/skmod/skmod.cpp'
app=extract(l,b'vptrlist_t::node_t *vptrlist_t::append(void *ptr)\n',b'\nvptrlist_t::node_t *vptrlist_t::append(node_t *pos', '85db6fd10fed8fb45e3b8d6d23739776c80a49eb504d56f54caac92f9f8ff14c')
rem=extract(l,b'void *vptrlist_t::remove_pos(node_t *n)\n',b'\nvptrlist_t::node_t *vptrlist_t::find_ptr(', '498ee9546b77b92c1530e671393cefa0f56e76641bb23e3fc5636c0b65f6e333')
flush=extract(s,b'SKMOD_API void skmod_flush_models()\n',b'\nSKMOD_API bool skmod_base_transform','8b76f8999cb0f82671303ccbe06cf9583b0040980d98b101c09d8d5b5cb0bf71')
if sys.argv[1]=='1':
    old=b'get_ptr(skmod_anims->get_first())';assert flush.count(old)==1;flush=flush.replace(old,b'get_ptr(node)')
out=(p/'prefix.cpp').read_bytes()+app+b'\n'+rem+b'\n'+flush+(p/'suffix.cpp').read_bytes()
assert hashlib.sha256(out).hexdigest()==('97089ad9f011b6c4a316048f619a0d6050be619c77a03d7a56aafedf63b3967f' if sys.argv[1]=='0' else '007ff32281e0b2116eb6d08128ecd38412a2e71b3031b4ce95fe01b0a70f28e5')
dest.write_bytes(out)
print(len(out),hashlib.sha256(out).hexdigest())
