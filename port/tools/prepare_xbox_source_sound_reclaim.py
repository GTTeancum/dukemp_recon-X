#!/usr/bin/env python3
"""Optional exact source-owned retirement ticket on normal sound deletion."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:raise SystemExit('usage: prepare_xbox_source_sound_reclaim.py APPROVED_OBSERVER_CPP NEW_CPP')
s=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(s).hexdigest() not in {'e5eb74bee73586be69176045126ad2106e45dee009621e8372c00479590dcf6c','434e50a719b0a6e2642b681e386e70834f5a9c609dda781f7e34baaa7f5ff10b'}:raise SystemExit('unexpected observer owner')
G=b'#if defined(DUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM) && DUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM\n'
def guard(b):return G+b+b'#endif\n'
def add(anchor,b):
 global s
 if s.count(anchor)!=1:raise SystemExit('ambiguous original callback owner')
 s=s.replace(anchor,anchor+b)
add(b'static SDL_AtomicInt stop;\n',b'\n'+guard(b'#include "xbox_audio_source_reclaim.inc"\n'))
add(b'static void drop(port_sound_t *s)\n{\n',guard(b'    const uint32_t pressure_ticket=psr_drop_ticket(s);bool pressure_removed=false;\n'))
add(b'\t\t\t*p = s->next;\n',guard(b'            pressure_removed=true;\n'))
a=b'\tSDL_free(s);\n}\n\nstatic void drop(port_voice_t *v)'
if s.count(a)!=1:raise SystemExit('ambiguous original drop owner')
s=s.replace(a,b'\tSDL_free(s);\n'+guard(b'    psr_drop_complete(pressure_ticket,pressure_removed);\n')+b'}\n\nstatic void drop(port_voice_t *v)')
add(b'\t\tcase ORDER_FORGET:\n',guard(b'            psr_take_forget(o.sound,o.number);\n'))
add(b'void port_sound_delete(port_sound_t *s)\n{\n',guard(b'    if(output&&psr_armed&&psr_armed==s){\n        const uint32_t ticket=psr_next;psr_armed=0;\n        order(ORDER_FORGET,s,0,(int)ticket);psr_posted=ticket;return;\n    }\n'))
with pathlib.Path(sys.argv[2]).open('xb') as f:f.write(s)
