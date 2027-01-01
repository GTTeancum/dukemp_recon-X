#!/usr/bin/env python3
"""Exact existing cache release with synthetic scalar allocation owners; no media."""
import pathlib,sys,hashlib
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2];out=pathlib.Path(sys.argv[1]);assert not out.exists();r=root/'port/platform'
s=(r/'sdl_sound.cpp').read_bytes();assert hashlib.sha256(s).hexdigest()=='0c88d3d9d3882cc0108ad3be94310d02665e8dc2073a58163abb0ab3d1b0bcd0'
def extract(a,b):
 assert s.count(a)==s.count(b)==1;return s[s.index(a):s.index(b,s.index(a))]
st=extract(b'struct decoded_t {',b'// A loop of a stream');a=b'static int bytes_of(const port_sound_t *s)';assert s.count(a)==1;b=s[s.index(a):s.index(b'\n',s.index(a))+1]
f=extract(b'static void forget_data(port_sound_t *s)\n',b'\nstatic void drop(port_sound_t *s)')
inc=(r/'xbox_audio_idle_cache_pressure.inc').read_bytes();assert hashlib.sha256(inc).hexdigest()=='03990e471b9bad0ee244e35d25107082eb8bd7ce2a60930cdfb2468910502deb';inc=inc.replace(b'#include "xbox_memory.h"\n',b'')
v=(p/'prefix.cpp').read_bytes()+st+(p/'model.cpp').read_bytes()+b+f+inc+(p/'suffix.cpp').read_bytes();assert hashlib.sha256(v).hexdigest()=='5721ee78e08e77735e15acf2f426da13c61214b7924604dc54e353802d017ee2',(len(v),hashlib.sha256(v).hexdigest());out.write_bytes(v)
