#!/usr/bin/env python3
"""Test exactly the native admission selector and original owner gate, no media."""
import os
from pathlib import Path
import subprocess
import tempfile

source = (Path(__file__).resolve().parents[1] / "platform/sdl_sound.cpp").read_text()
start = source.index("#if defined(DUKEMP_XBOX_AUDIO_LOOP_STREAM_1M)\n")
end = source.index("\n\n#if defined(DUKEMP_XBOX)\nstatic SDL_AudioDeviceID", start)
limit = source[start:end] + "\n"
bytes_of = "static int bytes_of(const port_sound_t *s) { return s->frames * s->channels * (int)sizeof(short); }\n"
policy = ("port_voice_t *port_voice_new(port_sound_t *s) { return add(s, false); }\n\n"
          "port_voice_t *port_voice_stream(port_sound_t *s, bool loop) { return add(s, !loop || bytes_of(s) > LONG_STREAM); }\n")
gate = "\tv->from = ring && s->file ? &v->own : &s->all;\n"
assert all(source.count(x) == 1 for x in (bytes_of, policy, gate))
fixture = r'''
#include <stdio.h>
#include <stdlib.h>
struct port_sound_t {int frames,channels;const void *file;int all;};
struct port_voice_t {int own,*from;};
static port_voice_t owner;
static port_voice_t *add(port_sound_t *s,bool ring){port_voice_t *v=&owner;
#include "stream_owner_under_test.inc"
return v;}
#include "stream_policy_under_test.inc"
static unsigned checks;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u\n",checks);abort();}}
static char token;
static port_sound_t sound(int bytes,int channels,bool encoded){
    ck(bytes>0&&channels>=1&&channels<=2&&bytes%(channels*2)==0);
    return {bytes/(channels*2),channels,encoded?&token:nullptr,0};
}
static bool is_ring(port_voice_t*v){return v->from==&v->own;}
int main(){
#if defined(DUKEMP_XBOX_AUDIO_LOOP_STREAM_1M)
    constexpr int want=1048576;constexpr bool reduced=true;
#else
    constexpr int want=4194304;constexpr bool reduced=false;
#endif
    ck(LONG_STREAM==want);
    auto a=sound(want,1,true);ck(!is_ring(port_voice_stream(&a,true)));
    a=sound(want+2,1,true);ck(is_ring(port_voice_stream(&a,true)));
    a=sound(want-2,1,true);ck(!is_ring(port_voice_stream(&a,true)));
    a=sound(want,2,true);ck(!is_ring(port_voice_stream(&a,true)));
    a=sound(want+4,2,true);ck(is_ring(port_voice_stream(&a,true)));
    a=sound(1927164,1,true);ck(is_ring(port_voice_stream(&a,true))==reduced);
    a=sound(1738754,1,true);ck(is_ring(port_voice_stream(&a,true))==reduced);
    a=sound(2,1,true);ck(is_ring(port_voice_stream(&a,false)));
    a=sound(want+2,1,false);ck(!is_ring(port_voice_stream(&a,true)));ck(!is_ring(port_voice_stream(&a,false)));
    a=sound(4194306,1,true);ck(!is_ring(port_voice_new(&a)));ck(is_ring(port_voice_stream(&a,true)));
    a=sound(1048576,1,true);ck(!is_ring(port_voice_new(&a)));
    printf("PASS %u source stream policy checks threshold=%d\n",checks,LONG_STREAM);return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="duke-stream-policy-") as d:
    p = Path(d)
    (p / "stream_owner_under_test.inc").write_text(gate)
    (p / "stream_policy_under_test.inc").write_text(limit + bytes_of + policy)
    (p / "test.cpp").write_text(fixture)
    for opt in ("-O0", "-O2"):
        for candidate in (False, True):
            flags = ["-DDUKEMP_XBOX=1"]
            if candidate:
                flags.append("-DDUKEMP_XBOX_AUDIO_LOOP_STREAM_1M=1")
            exe = p / "test"
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", opt, "-Wall",
                            "-Wextra", "-Werror", "-fsanitize=undefined", *flags,
                            str(p / "test.cpp"), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)
