#!/usr/bin/env python3
"""Standalone positive fixture from the exact approved generated particle source."""
import hashlib,pathlib,sys
if len(sys.argv)!=4:raise SystemExit('usage: generate.py GENERATED_PARTICLE_CPP ORIGINAL_HEADER NEW_FIXTURE')
a,b,o=map(pathlib.Path,sys.argv[1:]);s=a.read_text();header=b.read_text();p=pathlib.Path(__file__).resolve().parent;sha=lambda s:hashlib.sha256(s.encode()).hexdigest()
assert sha(s)=='f9b6d3939502c1820f824a26f6be9f15cf70c72b662a399cfda815d3f90ce100';assert sha(header)=='bcd5c7c2c95fca3c5693d568d7b185952fa4eacec7ce2b124f75928b949b835f'
prefix=(p/'prefix.cpp').read_text();decl=(p/'decl.cpp').read_text();suffix=(p/'suffix.cpp').read_text()
assert sha(prefix)=='2de8a0d366ca7f08583b9b007629bd47f76fca56a7324e48a0c12bb5ce137ede';assert sha(decl)=='69564b09bf8678a76761ed024979fabe948dd8bc2f7256b1fd72d36d1711dfe7';assert sha(suffix)=='358f5365c8cd0fe772bc3eae1a7d7b851b8b18cf362be102826a8db2cf4969ea'
def extract(text,start):
    a=text.index(start);opening=text.index('{',a);depth=1;idx=opening+1
    while depth:
        if text[idx]=='{':depth+=1
        elif text[idx]=='}':depth-=1
        idx+=1
    if text[idx]==';':idx+=1
    return text[a:idx]+'\n'
types=extract(header,'enum psys_collision_t')+extract(header,'struct psys_particle_t')+extract(header,'struct psys_mesh_part_t')+extract(header,'struct psys_mesh_t {')+extract(header,'struct psys_debris_t')
macro=s[s.index('#define MAKE_RGBA'):s.index('particle_system_t::particle_system_t()')]
methods=['particle_system_t::particle_system_t()', 'particle_system_t::~particle_system_t()','void particle_system_t::release()','void particle_system_t::alloc(', 'void particle_system_t::update(', 'void particle_system_t::draw_particles()', 'psys_particle_t *particle_system_t::add_particle()', 'void particle_system_t::remove_particle(', 'void particle_system_t::move_particles()', 'void particle_system_t::apply_gravity(', 'void particle_system_t::add_to_bounds(', 'bool particle_system_t::active()', 'psys_debris_t *particle_system_t::add_debris()','void particle_system_t::remove_debris(', 'void particle_system_t::move_debris()','void particle_system_t::move_debris_1()']
body=''.join(s[s.index(x):s.index('\n}\n',s.index(x))+3] for x in methods);comparison=extract(s,'static int compare_depth');flag='DUKEMP_XBOX_LAZY_PARTICLE_ARRAYS';out=prefix+types+macro+comparison
for lane,cls in enumerate(['baseline_particles','lazy_particles']):out+='#undef '+flag+'\n#define '+flag+' '+str(lane)+'\n'+decl.replace('PCLS',cls)+body.replace('particle_system_t',cls)
out+=suffix
assert len(out.encode())==45567 and sha(out)=='8c26460241fb6296973797687ac49bedc79e7cdcefb13d9b8d1b9157eb8466b7'
with o.open('x') as f:f.write(out)
