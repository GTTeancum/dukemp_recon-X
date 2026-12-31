#!/usr/bin/env python3
"""Optional diagnostic census cadence only, exact generated DXT owner."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:raise SystemExit('usage: prepare_xbox_pbgl_census_quantum.py EXACT_OWNER NEW_OWNER')
p,o=map(pathlib.Path,sys.argv[1:]);b=p.read_bytes();sha=lambda x:hashlib.sha256(x).hexdigest()
pins={'8fe713c8019b41a475ee8e9174d90fd44a12f735df9d4d5716754e2dc71b6cdf':(58409,'b54d5f180afd3526f7b6d73b3d364c32cb5046efd7310b8573e814e6ddc7c58c'),'397be71dae2ab45cf6c46c097ad723f0c8ea26865a4e4b4860366a2a3972cc13':(59072,'2274c98f7f80df2fb904d66a00190ad1e80b514bd4459a94561c483c5a8a73cb')}
if sha(b) not in pins:raise SystemExit('unexpected exact DXT owner')
n,h=pins[sha(b)];a=b'static void census_texture_state(uint32_t event)\n{';head=b'''#ifndef DUKEMP_XBOX_PBGL_CENSUS_QUANTUM
#define DUKEMP_XBOX_PBGL_CENSUS_QUANTUM 8u
#endif
#if DUKEMP_XBOX_PBGL_CENSUS_QUANTUM != 8u && DUKEMP_XBOX_PBGL_CENSUS_QUANTUM != 64u
#error "unsupported diagnostic texture census quantum"
#endif
'''
old=b'''    bool sample=event>=4u || (event==1u&&(census_alloc_events==1u||!(census_alloc_events&7u))) ||
       ((event==2u||event==3u)&&(census_free_events==1u||!(census_free_events&7u)));'''
new=b'''    bool sample=event>=4u ||
       (event==1u&&(census_alloc_events==1u||!(census_alloc_events&(DUKEMP_XBOX_PBGL_CENSUS_QUANTUM-1u)))) ||
       ((event==2u||event==3u)&&(census_free_events==1u||!(census_free_events&(DUKEMP_XBOX_PBGL_CENSUS_QUANTUM-1u))));'''
if b.count(a)!=1 or b.count(old)!=1:raise SystemExit('nonunique census seams')
if sha(head)!='574a3921c772653e9c44ac357f30274a6054ab1eb0593b40297e7d3b4c1e6e49' or sha(new)!='f3d3b694bfd37f2871c8fd55edad51de013c86d483399d56e354ed14e3805a7f':raise SystemExit('generator source mismatch')
x=b.replace(a,head+a,1).replace(old,new,1)
if len(x)!=n or sha(x)!=h:raise SystemExit('unexpected generated source')
with o.open('xb') as f:f.write(x)
