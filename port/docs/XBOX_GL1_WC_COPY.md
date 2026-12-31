# Detached write-combined packed vertex-stage copy evaluation

The current ordinary R47 resource receipt shows 2,486/2,486 completed
image/subimage attempts, 27,232-byte staging with only three growths,
154/154 completed reclamations and GL error zero. Latest physical
texture storage1,925,120 bytes, payload1,835,140, slack89,980. Small
texture ideal packing could at most save three additional pages
before ownership and layout limitations. No major new avoidable
allocation established; this is a CPU copy candidate, not a memory
reduction.

Original gl.cpp hands stride-zero position/normal/color/UV streams to
the existing packed stage path. The actual R47 map already includes
public PBGL `libpbgl:memory.obj::_pbgl_aligned_copy` and original
`pdclib:memcpy.obj`. The detached helper calls the pinned existing
PBGL SSE1 implementation only for >=64-byte, nonnull, 16-aligned,
disjoint in-range spans with real WC destination, then explicitly
sfence. Rejected path writes nothing and allows ordinary memcpy.
The existing original stage ownership, synchronization, validation,
and strided fallback would remain unchanged. No production caller
or build option is wired yet. Do not infer eligible workload share,
speed or visual parity from the map or fixture build.

Host gate/byte fixture, O0/O2 with trap UBSan, independently PASS
65,954 cases,225 fast selections,75,854,976 backing byte comparisons
each. Host mocks PBGL; no native timing claim. Actual pinned native
detached fixture linked with seven exclusive expected map owners.
XBE SHA256
7bd548b50bf24962056eddd546f1024227f31228c1ff3ddb8c1b9f7a4b49f5d7;
ISO SHA256
3e71725141cce5aef1b49ec43dedf8c4bc3ee1405fe623295f3f7bf1a5e492a5.
Fixture uses allocator's real WC pages and measures ABBA with exact
byte/guard checks and page restoration; no game, media, GPU state or
renderer changes. Native acceptance pending.

Named receipt `_duke_wc_stage_copy` 456 bytes/114 words, magic
454b5544 59504357 314c4758 54504352, version1 size456 seq2 status1
checks1727 hold0,224 cases/9 selected/215 fallback,23,901,271 exact
compared bytes, requested262272/actual266240,65 allocated pages and
after equals before. 13 rows at word23, seven words per row:
n/reps/base ticks lo-hi/fast ticks lo-hi/bytes per arm, nonzero QPC.
Only if native parity/timing passes, consider isolated legal
vertex/color GPU readback without production activation. No held
epoch or UV investigation.

Reproduce host:
```sh
for opt in O0 O2; do
    clang++ -std=c++17 -$opt -fsanitize=undefined -fsanitize-trap=undefined \
        -Iport/platform port/tests/xbox_gl1_wc_copy_smoke.cpp -o /tmp/wc-copy
    /tmp/wc-copy
done
```
Native build with pinned NXDK/PBGL/LLVM and new output path:
`port/tests/build_xbox_gl1_wc_copy_native.sh NXDK PBGL LLVM_BIN NEW_OUT`.
