"""Build the corrected-only fixture from exact ordinary source definitions."""
import argparse,hashlib,pathlib
p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=pathlib.Path);a=p.parse_args()
if not __debug__:raise SystemExit('HOLD: assertions required')
here=pathlib.Path(__file__).resolve().parent;root=here.parents[2]
def extract(path,start,end,sha):
    b=(root/path).read_bytes();i=b.index(start);j=b.index(end,i)
    r=b[i:j];assert hashlib.sha256(r).hexdigest()==sha,(path,start)
    return r
app=extract('src/p3shared/vlist.cpp',b'vptrlist_t::node_t *vptrlist_t::append(void *ptr)\n',b'\nvptrlist_t::node_t *vptrlist_t::append(node_t *pos', '85db6fd10fed8fb45e3b8d6d23739776c80a49eb504d56f54caac92f9f8ff14c')
rem=extract('src/p3shared/vlist.cpp',b'void *vptrlist_t::remove_first()\n',b'\nvoid vptrlist_t::remove_all()','5349f4799634d8f419408f10dae46b7ca5c12c25687461e5c2e6c9e7fdf2841a')
pos=extract('src/p3shared/vlist.cpp',b'void *vptrlist_t::remove_pos(node_t *n)\n',b'\nvptrlist_t::node_t *vptrlist_t::find_ptr(','498ee9546b77b92c1530e671393cefa0f56e76641bb23e3fc5636c0b65f6e333')
st=extract('src/include/game/gen/script_entity_e.h',b'struct script_command_t {',b'\n\nclass script_entity_e','5d9a1a31bc0b505cf1573bffc45dc94967219e4b9f3a4c80e2083f0112cd74a5')
assert st.count(b'\n};')==1
st=st.replace(b'\n};',b'\n\tstatic void *operator new(size_t);\n\tstatic void operator delete(void *);\n};')
ctor=extract('src/duke_base/classes/script_entity_e.cpp',b'script_command_t::script_command_t()\n',b'\nscript_entity_e::script_entity_e()','906145640ce7fd91118151016bc3e0dad1f8f2393fb44d6e26e3c968a84c3fb5')
data=(here/'pre.cpp').read_bytes()+app+b'\n'+rem+b'\n'+pos+b'\n'+st+b'\n'+ctor+(here/'post.cpp').read_bytes()
assert len(data)==6711 and hashlib.sha256(data).hexdigest()=='8d1bd8449da9614b5b65dd14d16b21deb6df60e85ffff5f803d141b6ac84cbee'
with a.output.open('xb') as f:f.write(data)
print('PASS exact corrected-only fixture source')
