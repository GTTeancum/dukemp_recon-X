#!/usr/bin/env python3
"""Test the unchanged source eviction loop with synthetic metadata only.
No decoder, sound file, voice playback, game data or actual device."""
import os
from pathlib import Path
import subprocess
import tempfile

source = Path(__file__).resolve().parents[1] / "platform/sdl_sound.cpp"
text = source.read_text()
start = text.index("#if defined(DUKEMP_XBOX)\n// Native 64 MiB budget:")
end = text.index("#if defined(DUKEMP_XBOX_AUDIO_LOOP_STREAM_1M)\n", start)
threshold = text[start:end]
assert threshold.count("enum { MOST_KEPT = 2 << 20 };") == 1
assert threshold.count("enum { MOST_KEPT = 16 << 20 };") == 1
expected = '''\twhile (d == &s->all && kept + size > MOST_KEPT) {
\t\tport_sound_t *oldest = 0;
\t\tfor (port_sound_t *o = sounds; o; o = o->next)
\t\t\tif (o->file && o->all.data && !o->voices && (!oldest || o->used < oldest->used))
\t\t\t\toldest = o;
\t\tif (!oldest)
\t\t\tbreak;
\t\tforget_data(oldest);
\t}
'''
assert text.count(expected) == 1, "original eviction loop changed"
probe = r'''
#include <cassert>
#include <cstdio>
''' + threshold + r'''
struct decoded_t { void *data; };
struct port_sound_t {
    const void *file; decoded_t all; int voices; unsigned used;
    port_sound_t *next; int bytes;
};
static port_sound_t *sounds;
static int kept, evicted_count;
static port_sound_t *evicted[8];
static int present;
static port_sound_t sound(bool encoded,bool decoded,int voices,unsigned used,int bytes,port_sound_t *next=0) {
    return {encoded?&present:nullptr,{decoded?&present:nullptr},voices,used,next,bytes};
}
static void forget_data(port_sound_t *s) {
    assert(s->file && s->all.data && !s->voices);
    assert(evicted_count<8 && kept>=s->bytes);
    evicted[evicted_count++]=s;
    kept-=s->bytes;s->all.data=nullptr;
}
static void setup(port_sound_t *list,int n) { sounds=list;kept=n;evicted_count=0; }
static bool original_policy(port_sound_t *s,decoded_t *d,int size) {
''' + expected + r'''
    // The real next source statement attempts original allocation; there
    // is no refusal merely because this soft target remains exceeded.
    return true;
}
int main() {
    const int u=MOST_KEPT/8;
#if defined(DUKEMP_XBOX)
    static_assert(MOST_KEPT==2*1024*1024,"Xbox soft target");
#else
    static_assert(MOST_KEPT==16*1024*1024,"host unchanged target");
#endif
    port_sound_t target=sound(true,false,1,10,0);
    auto old=sound(true,true,0,1,u);
    setup(&old,3*u);
    assert(original_policy(&target,&target.all,5*u) && evicted_count==0 && kept==3*u);

    // Oldest eligible encoded sounds are evicted in original list order;
    // older live and decoded-only (WAV) sounds are not evicted.
    auto wav=sound(false,true,0,0,u);
    auto active=sound(true,true,1,0,3*u,&wav);
    auto newer=sound(true,true,0,3,2*u,&active);
    old=sound(true,true,0,1,u,&newer);
    setup(&old,7*u);
    assert(original_policy(&target,&target.all,4*u));
    assert(evicted_count==2 && evicted[0]==&old && evicted[1]==&newer && kept==4*u);
    assert(active.all.data && wav.all.data);

    // No eligible sound: remain over target and proceed to original allocation.
    active=sound(true,true,2,0,5*u,&wav);wav=sound(false,true,0,0,4*u);
    setup(&active,9*u);
    assert(original_policy(&target,&target.all,u) && evicted_count==0 && kept==9*u);

    // A single requested allocation can exceed this *soft* target.
    old=sound(true,true,0,1,2*u);setup(&old,2*u);
    assert(original_policy(&target,&target.all,10*u) && evicted_count==1 && kept==0);

    // Private streaming ring bypasses the shared cache eviction.
    decoded_t own{};old=sound(true,true,0,1,10*u);setup(&old,10*u);
    assert(original_policy(&target,&own,3*u) && evicted_count==0 && kept==10*u);

    // Same-age eligible candidates preserve the original first-list tie break.
    newer=sound(true,true,0,1,7*u);
    old=sound(true,true,0,1,u,&newer);setup(&old,8*u);
    assert(original_policy(&target,&target.all,u) && evicted_count==1 && evicted[0]==&old && kept==7*u);

    // Encoded but not decoded sounds are not eligible.
    auto undecoded=sound(true,false,0,0,0,&newer);
    newer=sound(true,true,0,5,8*u);
    setup(&undecoded,8*u);
    assert(original_policy(&target,&target.all,u) && evicted_count==1 && evicted[0]==&newer);
    printf("PASS 7 synthetic unchanged eviction policy cases, soft target %d bytes\n", MOST_KEPT);
}
'''
with tempfile.TemporaryDirectory() as t:
    path = Path(t) / "policy.cpp"
    out = Path(t) / "policy"
    path.write_text(probe)
    for platform in ("host", "xbox-policy"):
        for level in ("0", "2"):
            cmd = [os.getenv("CXX","c++"), "-std=c++17", "-O"+level, "-Wall","-Wextra","-Werror","-fsanitize=undefined"]
            if platform != "host":
                cmd.append("-DDUKEMP_XBOX=1")
            subprocess.run(cmd + [str(path),"-o",str(out)],check=True)
            subprocess.run([str(out)],check=True)
