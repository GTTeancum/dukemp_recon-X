#!/usr/bin/env python3
"""Source-derived metadata-only fixture; no renderer or game assets."""
import pathlib,sys,hashlib
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2];out=pathlib.Path(sys.argv[1]);assert not out.exists();r=root/'port/platform'
s=(r/'xbox_pbgl_compat.cpp').read_bytes();assert hashlib.sha256(s).hexdigest()=='0cd58d1ce7a6312fae0523f21b2f2af48812cdcf626910c5d7da5c18ae8a9980';inc=(r/'xbox_gl1_texture_meta_lookup.inc').read_bytes();assert hashlib.sha256(inc).hexdigest()=='058a3b14ead06debe6a74ce01180331109302270d01d3ffbf4910b6fe8889338'
G=b'#if defined(DUKEMP_XBOX_GL1_TEXTURE_META) && DUKEMP_XBOX_GL1_TEXTURE_META\n';a=b'struct texture_t { GLuint name;';b=G+b'#include "xbox_gl1_texture_meta_lookup.inc"\n#endif\n';assert s.count(a)==s.count(b)==1;st=s[s.index(a):s.index(b)]
a=b'texture_t *find(GLuint id) {\n';b=b'bool power2(GLsizei x)';assert s.count(a)==s.count(b)==1;f=s[s.index(a):s.index(b)]
v=(p/'prefix.cpp').read_bytes()+st+G+inc+b'#endif\n'+f+(p/'suffix.cpp').read_bytes();assert hashlib.sha256(v).hexdigest()=='f825687309c1be627eba70888fa95b37acdf0ddfb041a0cc4369fc1007092a1e',(len(v),hashlib.sha256(v).hexdigest());out.write_bytes(v)
