#!/usr/bin/env python3
"""Compile the actual metadata-only observer against synthetic metadata.
No decoded samples, SDK device, assets, or source game execution."""
from pathlib import Path
import os, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
s=(root/"platform/sdl_sound.cpp").read_text()
start=s.index('#include "xbox_audio_cache_split.h"')
end=s.index('#if defined(DUKEMP_XBOX_AUDIO_STREAM_MEASURE)\n',start)
actual=s[start:end]
limit_start=s.index('#if defined(DUKEMP_XBOX_AUDIO_LOOP_STREAM_1M)\n')
limit_end=s.index('\n\n#if defined(DUKEMP_XBOX)\nstatic SDL_AudioDeviceID',limit_start)
limit=s[limit_start:limit_end]+'\n'
assert limit.count('enum { LONG_STREAM = 1 << 20 };') == 1
assert limit.count('enum { LONG_STREAM = 4 << 20 };') == 1
probe=r'''
#include <cassert>
#include <cstdio>
#include <climits>
#include <stdint.h>
struct decoded_t { void *data; int room; };
struct port_sound_t { const void *file; decoded_t all; int size,frames,channels,voices;port_sound_t *next; };
struct port_voice_t { decoded_t own,*from;port_sound_t *sound;bool playing;port_voice_t *next; };
static port_sound_t *sounds;
static port_voice_t *voices;
static int kept;
''' + limit + actual + r'''
int main() {
    static int present;
    constexpr int M=1<<20;
    port_sound_t ref={&present,{&present,0},3000,3*M/4,2,1,nullptr};
    port_sound_t eligible={&present,{&present,0},2000,2*M/4,2,0,&ref};
    port_sound_t wav={nullptr,{&present,0},0,M/4,2,1,&eligible};
    sounds=&wav;kept=6*M;
    port_voice_t ring={{&present,32768},nullptr,&ref,true,nullptr};ring.from=&ring.own;
    port_voice_t shared={{nullptr,0},&wav.all,&wav,false,&ring};
    voices=&shared;
    observe_audio_cache_split(false);
    const volatile auto &r=duke_xbox_audio_cache_split_receipt;
    assert(r.valid==1 && r.accounted==6*M && r.kept==6*M);
    assert(r.decoded_only==M && r.eligible==2*M && r.referenced==3*M);
    assert(r.encoded_copy_bytes==5000 && r.private_ring_bytes==131072);
    assert(r.shared_sound_count==3 && r.decoded_only_count==1 && r.eligible_count==1 && r.referenced_count==1);
    assert(r.voice_count==2 && r.shared_voice_count==1 && !r.playing_shared && r.ring_voice_count==1 && r.playing_ring==1 && r.allocated_ring_count==1);
#if defined(DUKEMP_XBOX_AUDIO_LOOP_STREAM_1M)
    static_assert(LONG_STREAM==M,"opt-in stream threshold");
    assert(r.ref_under_stream_bytes==0 && r.ref_under_count==0);
#else
    static_assert(LONG_STREAM==4*M,"default stream threshold");
    assert(r.ref_under_stream_bytes==3*M && r.ref_under_count==1);
#endif
    assert(r.largest_ref==3*M && r.largest_eligible==2*M);
    assert(r.sequence==2 && r.snapshots==1);
    observe_audio_cache_split(false);assert(r.snapshots==1);
    observe_audio_cache_split(true);assert(r.snapshots==2 && r.sequence==4);
    kept-=1;observe_audio_cache_split(false);
    assert(!r.valid && r.accounted==6*M && r.kept==6*M-1 && r.snapshots==3);
    ref.channels=3;observe_audio_cache_split(true);assert(!r.valid && r.invalid>0);
    ref.channels=2;ref.frames=INT_MAX;observe_audio_cache_split(true);
    assert(!r.valid && r.overflow>0 && r.referenced==UINT32_MAX);
    printf("PASS actual observer synthetic cache categories, ring/shared counts, accounting mismatch, invalid channels, overflow, stable snapshots; stream threshold %d bytes\n", LONG_STREAM);
}
'''
with tempfile.TemporaryDirectory() as t:
    p=Path(t)/"split.cpp";out=Path(t)/"split"
    p.write_text(probe)
    for level in ("0","2"):
        for selected in (False,True):
            flags=["-DDUKEMP_XBOX=1"]
            if selected:
                flags.append("-DDUKEMP_XBOX_AUDIO_LOOP_STREAM_1M=1")
            subprocess.run([os.getenv("CXX","c++"),"-std=c++17","-O"+level,"-Wall","-Wextra","-Werror","-fsanitize=undefined",*flags,"-I"+str(root/"platform"),str(p),"-o",str(out)],check=True)
            subprocess.run([str(out)],check=True)
