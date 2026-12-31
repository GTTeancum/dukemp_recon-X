#!/usr/bin/env python3
"""Optional native output packing only; preserve mixer/worker/SDK owners."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:
    raise SystemExit("usage: prepare_xbox_audio_s16_packed.py APPROVED_MIX_CPP NEW_CPP")
s=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(s).hexdigest() not in {
    "0c88d3d9d3882cc0108ad3be94310d02665e8dc2073a58163abb0ab3d1b0bcd0",
    "7ebed2d5421d8deacbf34046baaa740b92659bb462b588e5e9c8419da5893edf",
}:
    raise SystemExit("unexpected exact approved app mixer")
def once(a,b):
    global s
    if s.count(a)!=1:raise SystemExit("unexpected exact S16 conversion anchor")
    s=s.replace(a,b,1)
once(b'#include "xbox_sdl2_audio.h"\n',b'#include "xbox_sdl2_audio.h"\n#if defined(DUKEMP_XBOX_AUDIO_PACKED_S16) && DUKEMP_XBOX_AUDIO_PACKED_S16\n#include "xbox_audio_s16_packed.h"\n#endif\n')
old=b'''        for (int i=0;i<frames*2;i++) {
            float scaled=buffer[i]*32768.f;
            dst[i]=(Sint16)(scaled>=32767.f?32767:scaled<=-32768.f?-32768:(int)scaled);
#if defined(DUKEMP_XBOX_AUDIO_DIAGNOSTIC)
            actual_nonzero+=dst[i]!=0;
#endif
        }
'''
once(old,b'''#if defined(DUKEMP_XBOX_AUDIO_PACKED_S16) && DUKEMP_XBOX_AUDIO_PACKED_S16
        port_xbox_audio_s16_packed(buffer,dst,(size_t)frames*2u);
#if defined(DUKEMP_XBOX_AUDIO_DIAGNOSTIC)
        for (int i=0;i<frames*2;i++) actual_nonzero+=dst[i]!=0;
#endif
#else
'''+old+b'''#endif
''')
with pathlib.Path(sys.argv[2]).open("xb") as f:f.write(s)
print("exact optional packing source",hashlib.sha256(s).hexdigest())
