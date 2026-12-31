#!/usr/bin/env python3
"""Private detached animation-group storage fixture; no assets or guest I/O."""
import hashlib
import pathlib
import sys

def require(ok, msg):
    if not ok:
        raise SystemExit(msg)

def pinned(data, expected, label):
    require(hashlib.sha256(data).hexdigest() == expected, 'pin mismatch: ' + label)
    return data

def extract(data, start, end, expect, label):
    require(data.count(start) == 1 and data.count(end) == 1, 'anchor mismatch: ' + label)
    a = data.index(start); b = data.index(end)
    require(a < b, 'anchor order: ' + label)
    return pinned(data[a:b], expect, label)

p = pathlib.Path(__file__).resolve().parent
root = p.parents[2]
if len(sys.argv) != 3 or sys.argv[1] not in ('0','1'):
    raise SystemExit('usage: prepare_fixture.py 0|1 NEW_CPP')
mode = sys.argv[1]
dest = pathlib.Path(sys.argv[2])
require(not dest.exists(), 'output already exists')
hdr = pinned((root/'src/include/game/anim_set.h').read_bytes(),
             'd2a6bd612f930f58a307cdeed252c29c7257a799d4a29ad47917266c7745ebae', 'header')
src = pinned((root/'src/duke_base/anim_set.cpp').read_bytes(),
             '61af94db15599ab05e32d9d8b4ad88f4e4de1f3aa6e2231da93c535aecb32493','source')
h = extract(hdr,b'struct anim_desc_t {',b'#endif',
            '5a75da06599e83c0f01bf84feaf38568fda58590ea4cb2a3398c75d4c100f5df','type/class definitions')
c = extract(src,b'anim_set_t::anim_set_t()\n',b'\nvoid anim_set_t::add_ref()',
            'bc0e596ae3c7acebc919110d2a7f28a79c7b2a97cbbc09aabc6658eb7eba4fd0','constructor/destructor')
l = extract(src,b'\t\t\t\t\t\tid_count = count;',b'\n\t\t\t\t\t\tfor (int i = 0; i <= high; i++)',
            '7049def82b49ad33aa985120c2f7726b65f284e56f0091a048e3003a2da1b12a','load allocation')
g = extract(src,b'void anim_set_t::grow_groups(int count)\n',b'\n\n\n// The value with the index',
            'c6258f82fc9214a344bd033f472647b6d77b8a47fd58c734e5fdbe04e069aba1','growth')
u = extract(src,b'void anim_set_t::unload(int anims)\n',b'\n// The original takes the size',
            '6383743e1d99c3973715854de1862d907d91f181fbf0bf03a476778550cea243','unload')
if mode == '1':
    old=b'sizeof(anim_desc_t)'; new=b'sizeof(anim_group_t)'
    require(l.count(old)==2 and g.count(old)==2,'storage unit occurrences')
    l=l.replace(old,new); g=g.replace(old,new)
out = (p/'prefix.cpp').read_bytes()+h+b'\n'+c+b'\nvoid anim_set_t::load(const char*,const char*,int count){if(!loaded&&count>0){\n'+l+b'\nloaded=1;}}\n'+g+b'\n'+u+(p/'suffix.cpp').read_bytes()
expected={'0':'822d25627362fbc13d807134ff324427ed5ae13f15e279c2cc2d8f5bc9832a69',
          '1':'80a7f39f8bef89c3faac1b914374b06dc14cc84b58c7565f618166c26a826b13'}[mode]
pinned(out,expected,'generated fixture')
with dest.open('xb') as f:
    f.write(out)
print(len(out),expected)
