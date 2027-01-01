#!/usr/bin/env python3
"""Optional immutable app-side encoded-size query; no audio data or decoder changes."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:raise SystemExit("usage: prepare_xbox_source_sound_cache.py APPROVED_MIX_CPP NEW_CPP")
s=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(s).hexdigest() not in {
 "0c88d3d9d3882cc0108ad3be94310d02665e8dc2073a58163abb0ab3d1b0bcd0",
 "7ebed2d5421d8deacbf34046baaa740b92659bb462b588e5e9c8419da5893edf"
}:raise SystemExit("unexpected app source")
a=b'\nvoid port_sound_delete(port_sound_t *s)\n'
body=b'''
extern "C" int port_xbox_sound_encoded_bytes(const port_sound_t *s,uint32_t *out)
{
    if(!s||!out)return 0;
    // Only the still-live engine source owner calls. The fields are immutable
    // until ORDER_FORGET transfers ownership; never inspect media data.
    if(!s->file){if(s->size)return 0;*out=0;return 1;}
    if(s->size<=0||(uint32_t)s->size>64u*1024u*1024u)return 0;
    *out=(uint32_t)s->size;return 1;
}
'''
if s.count(a)!=1:raise SystemExit("ambiguous sound delete owner")
guard=b'#if defined(DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE) && DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE\n'+body+b'#endif\n'
with pathlib.Path(sys.argv[2]).open('xb') as f:f.write(s.replace(a,b'\n'+guard+a))
