#!/usr/bin/env python3
"""Exact ordinary animation set release and corrected collection fixture."""
import hashlib, pathlib, sys
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2];src=root/'src'
assert len(sys.argv)==2;dest=pathlib.Path(sys.argv[1]);assert not dest.exists()
def extract(path,start,end,sha):
 b=(src/path).read_bytes();assert b.count(start)==1;a=b.index(start);v=b[a:b.index(end,a)];assert hashlib.sha256(v).hexdigest()==sha,(path,len(v));return v
prefix=(p.parent/'xbox_skmod_anim_flush/prefix.cpp').read_bytes()
old=b'    if(g.id%3==0){++errors;return 1;} // mock error; original ignores status\n';assert prefix.count(old)==1;prefix=prefix.replace(old,b'')
old=b'#define P3_API\n';assert prefix.count(old)==1;prefix=prefix.replace(old,b'#ifndef NXDK\nenum room_type_t { fixture_unused_room };\n#endif\n#define P3_API\n')
app=extract('p3shared/vlist.cpp',b'vptrlist_t::node_t *vptrlist_t::append(void *ptr)\n',b'\nvptrlist_t::node_t *vptrlist_t::append(node_t *pos','85db6fd10fed8fb45e3b8d6d23739776c80a49eb504d56f54caac92f9f8ff14c')
rem=extract('p3shared/vlist.cpp',b'void *vptrlist_t::remove_pos(node_t *n)\n',b'\nvptrlist_t::node_t *vptrlist_t::find_ptr(','498ee9546b77b92c1530e671393cefa0f56e76641bb23e3fc5636c0b65f6e333')
flush=extract('skmod/skmod.cpp',b'SKMOD_API void skmod_flush_models()\n',b'\nSKMOD_API bool skmod_base_transform','8b76f8999cb0f82671303ccbe06cf9583b0040980d98b101c09d8d5b5cb0bf71');old=b'get_ptr(skmod_anims->get_first())';assert flush.count(old)==1;flush=flush.replace(old,b'get_ptr(node)')
unload=extract('skmod/skmod.cpp',b'SKMOD_API bool skmod_unload_animation(skmod_anim_t *anim)\n',b'\nSKMOD_API void skmod_play_animation','2141dbdc6012f065b1802c982207ba7407efed3058e97a96ad57d20654ba14da')
defs=extract('include/game/anim_set.h',b'struct anim_desc_t {',b'\n#endif','0ed5692a8d1cb9d9d0ee39480568b9a8016c54d892150ce083c87c47b00fd446')
ctor=extract('duke_base/anim_set.cpp',b'anim_set_t::anim_set_t()\n',b'\nint anim_set_t::anim_count','345de8368bb5b1c31031ab56fbf34e121027001a88ac268da4c95bfb3fee88c4')
unload_set=extract('duke_base/anim_set.cpp',b'void anim_set_t::unload(int anims)\n',b'\n// The original takes the size','6383743e1d99c3973715854de1862d907d91f181fbf0bf03a476778550cea243')
ai=extract('duke_base/ai_server.cpp',b'void ai_server_t::unload_anim_sets(bool all)\n',b'\nobject_e *ai_server_t::nearest_target','566e22fc2548ee2216c84beb4aae43db3414b2c7e794da415c44ab47e567e0b2')
v=b'\n'.join([prefix,app,rem,flush,(p/'ext.cpp').read_bytes(),unload,defs,ctor,unload_set,ai,(p/'suffix.cpp').read_bytes()]);assert hashlib.sha256(v).hexdigest()=='766d81d2d57dd0f44d4e2d3b5f68bd6a5728b47046930dbc196c136baf24d3a1',(len(v),hashlib.sha256(v).hexdigest());dest.write_bytes(v)
