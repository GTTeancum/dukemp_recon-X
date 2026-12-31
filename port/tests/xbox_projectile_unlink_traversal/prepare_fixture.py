#!/usr/bin/env python3
"""Generate corrected-only synthetic reverse-reference traversal fixture."""
import hashlib,json,pathlib,sys

def require(ok,msg):
    if not ok: raise SystemExit(msg)
def pin(data,expected,label):
    require(hashlib.sha256(data).hexdigest()==expected,'pin mismatch: '+label)
    return data
def extract(data,a,b,sha,label):
    require(data.count(a)==1 and data.count(b)==1,'anchor mismatch: '+label)
    lo,hi=data.index(a),data.index(b)
    require(lo<hi,'anchor order: '+label)
    return pin(data[lo:hi],sha,label)

p=pathlib.Path(__file__).resolve().parent;root=p.parents[2]
if len(sys.argv)!=2: raise SystemExit('usage: prepare_fixture.py NEW_CPP')
dest=pathlib.Path(sys.argv[1]);require(not dest.exists(),'output exists')
def src(name,sha): return pin((root/'src'/name).read_bytes(),sha,name)
l=src('p3shared/vlist.cpp','9d297312f8c5a223a007892afe75014b0cb8627b8992b49f46c589dfbb26f68a')
src('include/p3/p3_list.h','121b83be9489fd64b57195b5a8b23115d245761596fe3b834b6ac91fa5c41874')
a=src('duke_base/classes/actor_base_e.cpp','0d9e88929058b921bdef77780430fd0f7221e373cab3ca301097041813b15a88')
w=src('duke_base/classes/actor_weapon_e.cpp','9278116e051a84eb203daf6a86d190ae093383b9df1863294560bec94501eddb')
d=src('duke_base/classes/actor_proj_damage_e.cpp','a891c3c0251c619679be0726e46a89b8e819f317694debb525791fdce294e7b9')
app=extract(l,b'vptrlist_t::node_t *vptrlist_t::append(void *ptr)\n',b'\nvptrlist_t::node_t *vptrlist_t::append(node_t *pos','85db6fd10fed8fb45e3b8d6d23739776c80a49eb504d56f54caac92f9f8ff14c','append')
rem=extract(l,b'void *vptrlist_t::remove_pos(node_t *n)\n',b'\nvptrlist_t::node_t *vptrlist_t::find_ptr(','498ee9546b77b92c1530e671393cefa0f56e76641bb23e3fc5636c0b65f6e333','remove')
find=extract(l,b'vptrlist_t::node_t *vptrlist_t::find_ptr_try(',b'\n// Moves all nodes of l to the start of this list.','86daff354dbe5b5ffaf093f992ae50d29f37650dba71aeb75e70ca1845fa518c','find')
ab=extract(a,b'void actor_base_e::add_fired_projectile(',b'\nvoid actor_base_e::alert_monsters(','42d058e0a91962f06f53f29e360cd70f809fcc7d575f66be11080522e7f737ec','shooter list')
aw=extract(w,b'void actor_weapon_e::track_projectile(',b'\nactor_base_e *actor_weapon_e::get_wielder(','6f57dfe612e676be32b711dddf7c3118884224e851a0fb510496f201154a6d1d','weapon list')
ad=extract(d,b'void actor_proj_damage_e::set_launch_weapon(',b'\nvoid actor_proj_damage_e::launch_with_velocity(','c2e9079f6c25068541e640d117c15f33a5f17c1c331e8fb0745dad2acd7b48e6','inverse setters')
des=extract(d,b'actor_proj_damage_e::~actor_proj_damage_e()\n',b'\nvoid actor_proj_damage_e::init()','017e0f0f7d2b7ad1cba3978af3455fc51b3a1b788fdbe8823ab9ccc740227bcf','projectile destructor')
manifest=json.loads(pin((root/'port/xbox_projectile_unlink_traversal_overlay.json').read_bytes(),'aca78df78329beb8541d00f9dfdbcd456e27adf3a8c74f1c0ad234d1a2619705','manifest'))
edits=manifest['changes'][0]['edits'];require(len(edits)==2,'manifest edits')
def fixed(fragment,entry,path):
    require(entry[0]==path,'manifest path')
    old,repl=entry[1].encode(),entry[2].encode()
    head=b'#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_PROJECTILE_UNLINK_TRAVERSAL)\n'
    tail=b'\n#else\n'+old+b'\n#endif'
    require(fragment.count(old)==1 and repl.startswith(head) and repl.endswith(tail),'guard mismatch')
    return fragment.replace(old,repl[len(head):-len(tail)])
ab=fixed(ab,edits[0],'src/duke_base/classes/actor_base_e.cpp')
aw=fixed(aw,edits[1],'src/duke_base/classes/actor_weapon_e.cpp')
out=(p/'prefix.cpp').read_bytes()+b'\n'.join([app,rem,find,ab,aw,ad,des])+(p/'suffix.cpp').read_bytes()
sha='3f2a12bc15e1affcd2380eb476eec8d1a5c5888233f1bcdcce9b243d7cee6da1';pin(out,sha,'generated corrected-only fixture')
with dest.open('xb') as f:f.write(out)
print(len(out),sha)
