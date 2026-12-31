#!/usr/bin/env python3
import hashlib,json,pathlib,sys

def require(ok,msg):
    if not ok: raise SystemExit(msg)
def pin(data,sha,label):
    require(hashlib.sha256(data).hexdigest()==sha,'pin mismatch: '+label)
    return data
def extract(data,a,b,sha,label):
    require(data.count(a)==1 and data.count(b)==1,'anchor mismatch: '+label)
    lo,hi=data.index(a),data.index(b);require(lo<hi,'anchor order: '+label)
    return pin(data[lo:hi],sha,label)
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2]
if len(sys.argv)!=2:raise SystemExit('usage: prepare_fixture.py NEW_CPP')
dest=pathlib.Path(sys.argv[1]);require(not dest.exists(),'output exists')
def src(name,sha):return pin((root/'src'/name).read_bytes(),sha,name)
l=src('p3shared/vlist.cpp','9d297312f8c5a223a007892afe75014b0cb8627b8992b49f46c589dfbb26f68a')
src('include/p3/p3_list.h','121b83be9489fd64b57195b5a8b23115d245761596fe3b834b6ac91fa5c41874')
src('include/p3/p3_collide.h','12bf3143b4c910f1b1f5a528d6f0383e8853e6364de9b63894a383783de3dcb0')
original=src('duke_base/classes/player_state_6.cpp','96adca1faaf3b120b8f71edeffed4a0fa64eb76f07762f7b85e4a213d532b4bb')
a=extract(l,b'void vdatalist_t::init_mm(unsigned int size, unsigned int n, bmem_manager *mm)',b'\nvdatalist_t::node_t *vdatalist_t::append(node_t *pos)','a7af9dd8ce68c7d03fa3d49a11c9ae7e1946c465567de30749931093ca422c2d','list init/insert/append')
b=extract(l,b'void vdatalist_t::remove_last()\n',b'\nvoid vdatalist_t::remove_pos(node_t *n)','552966ad5573f4a9778c5e29973b32e0443e7db99befbfcff001af9ab9c9609e','list remove last/all')
h=src('p3shared/collision_history.cpp','40b7d310aea5682fd1df79ff6625c41a96bfb3e1c325e6586053f18fbbb76e4e')
needle=b'collision_history_t::collision_history_t()\n';require(h.count(needle)==1,'history anchor')
h=pin(h[h.index(needle):],'483c1d294a55422890ecf93ff8d221cd807fd5ab30f3e6efbab861839caf26c1','history')
manifest=json.loads(pin((root/'port/xbox_ladder_collision_payload_overlay.json').read_bytes(),'eacc226925669508b03bf23a700170555c4eea484c6e5dbf608c26d70abf8c6d','manifest'))
file,old,repl=manifest['changes'][0]['edits'][0];require(file=='src/duke_base/classes/player_state_6.cpp','path')
old,repl=old.encode(),repl.encode();head=b'#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_LADDER_COLLISION_PAYLOAD)\n';tail=b'\n#else\n'+old+b'\n#endif'
require(original.count(old)==1 and repl.startswith(head) and repl.endswith(tail),'guard mismatch')
owner=repl[len(head):-len(tail)]+b'\n'
prefix=(p/'prefix.cpp').read_bytes();needle=b'static colldesc_t*first(fixture_player*p){\n';require(prefix.endswith(needle),'fixture prefix')
out=prefix[:-len(needle)]+a+b'\n'+b+b'\n'+h+b'\n'+needle+owner+(p/'suffix.cpp').read_bytes()
sha='2df5279e61ad7bf90129afdbb9adecab22801758beb86da7c57104d7f3252b23';pin(out,sha,'generated corrected-only fixture')
with dest.open('xb') as f:f.write(out)
print(len(out),sha)
