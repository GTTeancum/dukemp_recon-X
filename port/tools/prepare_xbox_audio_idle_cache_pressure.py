#!/usr/bin/env python3
"""Optional original idle-worker cache retirement, no decoder changes."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:raise SystemExit('usage: prepare_xbox_audio_idle_cache_pressure.py APPROVED_RECLAIM_CPP NEW_CPP')
s=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(s).hexdigest() not in {'85ac7137fcfc7cbb936796c0cddc60760bd0d95c9223431caba517d889a716ee','06b97e9c2ada41e804c3c5987d86ab78c23348f1e9a83551194ed7cfcc09c628'}:raise SystemExit('unexpected original app owner')
G=b'#if defined(DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE) && DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE\n'
def guard(x):return G+x+b'#endif\n'
a=b'\tSDL_zero(s->all);\n}\n\nstatic void drop(port_sound_t *s)';assert s.count(a)==1
s=s.replace(a,b'\tSDL_zero(s->all);\n}\n\n'+guard(b'#include "xbox_audio_idle_cache_pressure.inc"\n')+b'\nstatic void drop(port_sound_t *s)')
a=b'\tDUKE_CACHE_SPLIT(v==0);\n\tif (!v) {\n\t\tSDL_UnlockAudioStream(output);\n';assert s.count(a)==1
s=s.replace(a,b'\tDUKE_CACHE_SPLIT(v==0);\n\tif (!v) {\n'+guard(b'        const idle_cache_choice eviction=icp_choose();\n')+b'\t\tSDL_UnlockAudioStream(output);\n'+guard(b'        icp_retire(eviction);\n'))
with pathlib.Path(sys.argv[2]).open('xb') as f:f.write(s)
