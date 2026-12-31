#!/usr/bin/env python3
"""Guarded ordinary diagnostic cadence; no codec/storage/source mutation."""
import hashlib,pathlib,sys
if len(sys.argv)!=3: raise SystemExit('usage: prepare_xbox_dxt_opacity_sample64.py EXACT_INC NEW_INC')
p,o=map(pathlib.Path,sys.argv[1:]); b=p.read_bytes()
if hashlib.sha256(b).hexdigest()!='8bce5a86e4f3f953db886c203dab60d00c1bde63efd9068fce6bfad8e5fbdcf2': raise SystemExit('unexpected observer source')
old=b'    if(force||opacity_events==1u||!(opacity_events&7u))opacity_sample();'
new=b'''#if defined(DUKEMP_XBOX_DXT_OPACITY_SAMPLE_64) && DUKEMP_XBOX_DXT_OPACITY_SAMPLE_64
    if(force||opacity_events==1u||!(opacity_events&63u))opacity_sample();
#else
    if(force||opacity_events==1u||!(opacity_events&7u))opacity_sample();
#endif'''
if b.count(old)!=1:raise SystemExit('nonunique event cadence seam')
x=b.replace(old,new,1)
if len(x)!=5158 or hashlib.sha256(x).hexdigest()!='dd21df321933e686c9b0b6e544b81434948e1b696a19cef3dfa133a72a6d3ab7':raise SystemExit('unexpected generated source')
with o.open('xb') as f:f.write(x)
