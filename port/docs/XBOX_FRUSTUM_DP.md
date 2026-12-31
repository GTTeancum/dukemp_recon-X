# Optional ordered scalar sphere-culling accessor reduction

`DUKEMP_XBOX_FRUSTUM_DP` is OFF by default and applies only to the
core prism3d source unit. Original source remains intact. The existing
constructor-preserving O0 scalar routine performs seven out-of-line
vector accessor calls per plane (up to 42 for six planes). The
candidate uses the same accessor to obtain component zero once per
position and once per plane (up to seven calls), after the original
dirty refresh. All multiply/add/subtract/add operations, comparison,
plane order and early exit remain unchanged; no SIMD regrouping,
approximation, matrix or frustum creation change.

Independent exact pinned target compilation: normalized OFF object
13,790B SHA80a5fc9e (same original normalized member), ON13,686B
normalized SHAa7bb0bb8d2f84911e165fa570bd99dda8e9eae28775e538e69cf5cb425922c3c.
All46 external identities, all28 COFF sections and exact grouped
constructor .CRT$XCU DIR32 relocation retained; text6334→6270.
No measured per-function frame time. R47 actual normal rendering
receipt at original save: 2029 presents, 248597 draw calls,
162370 indexed draws and9485813 submitted vertices. The source has
35 direct call references across28 .cpp units (not all necessarily
active; existing alternate batched path untouched). This demonstrates
relevance, not measured attribution.

Detached fixture uses original vector classes and independent ordered
binary32 oracle, finite inputs and signed zero only, boundary and
random cancellation cases, synthetic dirty refresh model explicitly
not a real engine frustum-update test. Root ran actual host O0/O2/Os
OFF and ON: six PASS, each 1749090 assertions /249870 cases.
Independent pinned target O0/O2/Os OFF and ON compiled. No native
runtime or gameplay performance claim; no production activation.

From repo root:
```sh
cat port/tests/xbox_frustum_dp_prefix.inc port/functions/rend_projection.cpp \
    port/tests/xbox_frustum_dp_suffix.inc > /tmp/duke-frustum-dp.cpp
for opt in O0 O2 Os; do
    for on in 0 1; do
        clang++ -std=gnu++98 -fms-extensions -fno-builtin -ffp-contract=off \
            -Wall -Wextra -Werror -Wno-sign-compare -isystem src/include \
            -DDUKEMP_XBOX_FRUSTUM_DP=$on -$opt /tmp/duke-frustum-dp.cpp \
            -o /tmp/duke-frustum-dp
        /tmp/duke-frustum-dp
    done
done
```

## Detached genuine guest timing build

New fixture uses the actual pinned fragment in two separate O0
translation units and a separate O2 timing driver. Root verified
seven exclusive linked owners, original/candidate set/check/scan
and the named receipt; exact prebuilt main object is not rebuilt.
Pinned Xbox XBE SHA256
6b572a8427a57634669b22b9b744cca43c86b0e4faf33e588bc2de61f256a8b7,
ISO SHA256
aac574c35b59778468cff3527d28ca5253c37f2211ec58191b441f9806faeca3.
Fixture uses actual guest performance counter, ABBA in five
deterministic visibility profiles, independent binary32 oracle,
empty-plane checks, immutable coefficient/position/radii bytes.
Named receipt `_duke_frustum_native` 536 bytes, seq2/status1,
15476 expected checks, rows5, empty32, four65536-call arms per
profile, verified3072 per row. Expected visible/first/other/last
counts [512,0,0,0], [0,512,0,0], [0,0,0,512], [206,153,0,153],
[208,75,175,54]. Native execution remains pending. No game
performance or default activation claim.
`port/tests/xbox_frustum_native/build.sh NXDK LLVM_BIN NEW_OUT`.

Actual detached native execution passed both identical536-byte
terminal reads, seq2/status1/checks15476/hold0, all five independently
expected oracle distributions, 3072 exact verifies per row,
65536 calls per ABBA arm, exact positive counts and unchanged
input bytes. QPC frequency3,375,000 Hz; equal-call two-arm totals:

| profile | baseline ms | candidate ms | speedup |
|---|---:|---:|---:|
| all visible | 934.89 | 323.46 | 2.89x |
| first plane rejects | 155.44 | 67.31 | 2.31x |
| last plane rejects | 885.73 | 306.56 | 2.89x |
| mixed, visible206 | 658.18 | 302.63 | 2.17x |
| mixed, visible208 | 500.46 | 178.80 | 2.80x |

These are native emulator timing of the two exact isolated source
loops, not measured end-to-end FPS, physical Xbox latency or active
ordinary frustum workload frequency. A separately isolated ordinary
game link can now be prepared with only the relevant prism3d archive
member replaced; keep the default OFF and qualify normal replay
before any production use.

R49 independent normal candidate prepared against R47, not combined
with WC. Exact old OFF member normalized replay passed; only
prism3d member044 changed (14244→14140B), all62 other member
bytes/order identical. Baseline map exact except timestamp,
all candidate public/private identity and constructor multisets
exact, full static audit passed. XBE
46342c59b8656c4ba7fdac30788f7823018c1121b9428eb433c39f273d48d269,
ISO a6e7a220cf6d508a2f2c14f56d1cc633fb635fb08e1f4e8b7d64d3c67f42c169;
all27 private disc files identical except XBE. Native ordinary
game qualification pending; original default remains OFF.
