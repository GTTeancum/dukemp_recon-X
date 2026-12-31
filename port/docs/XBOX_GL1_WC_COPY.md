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

## Detached legal GPU parity fixture, both arms linked

Private generated compat source 2618643068da0612f18f1b86746cc14a5f1415d397ea2aedcc6ba9ef585b5f12
uses exact pinned original compat input and exact candidate header,
corresponding single packed-copy branch only. Exposes only synthetic
owned stage bytes/alignment/actual allocation for this isolated test.
Ordinary production compat is unchanged. Both arms link actual
corrected 32 public state owners and exact named fixture owners;
sole optional import difference is the existing PBGL aligned copy.
No textures or texture-coordinate client state, no epoch changes.

OFF XBE 9f168b905b5be7db4aa0f53ed3fe9cbecb698f7e84dd078d4dce0df051f596a6,
ISO b2aac176c2558d7b65d560b1ad30acb69a92c0fab8e6da1fe1a93ca6094c731e.
ON XBE dd88319d0b804d97f0a403448b30140498f544f9789640813cc76f6e054c97d0,
ISO 57ccfafc1807367abe4966b33512354a10c1a097510bdf0b9964a08a221cb622.

Native expected named `_duke_wc_gpu` 584 bytes, 146 words, magic
454b5544 47504357 314c4758 54504352, version1 size584 seq2 status1
checks148 hold0, arm0/1, 10 rows/draws/presents,30 RGB reads,
11 eligible aligned spans (eligibility not execution count),
26256 exact stage bytes/164480 immutable source bytes;
logical1536/actual4096 first 7 rows, logical6144/actual8192 last3,
2 total allocations and 2 actual pages restored on release.
Exact numeric readback: alternating blue/red-left, green-right
except small row5, center black. No guest execution yet. Run
detached WC CPU timing first; if it establishes a benefit then
OFF GPU independently against the expected numeric values before
ON. Do not activate production without both; no end-to-end FPS
claim. `port/tests/build_xbox_gl1_wc_gpu_smoke.sh NXDK PBGL LLVM_BIN 0|1 NEW_OUT`.

## Native true WC allocation/parity/timing PASS

Actual detached Xemu execution returned two byte-identical 456-byte
terminal receipts (seq2/status1/checks1727/hold0). All224 test
cases, 9 eligible and215 rejected/fallback cases,23,901,271 exact
byte comparisons, actual266240-byte allocation, 65 physical pages
allocated (16071→16006) and fully restored (16071). QPC frequency
3,375,000 Hz. All13 independent ABBA rows passed exact source/dest
guard validation. Representative totals per equal-byte arm:

| span bytes | scalar ms | existing aligned PBGL ms | ratio |
|---:|---:|---:|---:|
|64|28.97|4.60|6.29x|
|96|30.67|12.01|2.55x|
|128|33.32|2.24|14.88x|
|256|29.11|2.43|11.98x|
|512|26.36|1.58|16.69x|

Observed ratios across all13 rows ranged 2.55x–64.21x in this one
detached emulated byte-copy experiment. No measured ordinary
eligible workload fraction, no normal-game FPS or physical Xbox
timing claim. The separate legal GPU OFF/ON readback remains
required before any normal-build opt-in.

## Native legal regular GPU parity: OFF and ON PASS

Actual baseline OFF first, then the optional ON arm. Each returned
two exactly identical terminal584-byte receipts, seq2/status1,
148 checks/hold0. All ten real draws/presents, 30 exact RGB
readbacks, 26,256 active staged bytes, 164,480 immutable source
backing bytes, 11 independently eligible packed attribute spans.
Both actual stage capacities/ownership matched: first seven rows
1536 logical/4096 physical, last three 6144 logical/8192 physical,
two allocations and actual page count14516→14518 on final release.
Every row is exactly equal between OFF/ON except arm label in the
header, and both separately match the predeclared independent
numeric pixel expectations. No texture-coordinate tests or held
render state exercised. This qualifies the narrow ordinary
packed-stage copy path for an isolated opt-in game build, not
whole-game parity, actual workload frequency or FPS claims.

### R48 isolated normal-build candidate (qualification only)

A private R47 baseline replay pinned all 68 input files and
compiled the exact original compatibility source at its original
path, reproducing the original normalized object. Applied only
the two approved packed-stage WC guard edits to a private copy.
An initial private candidate compiled at a different file path
changed compiler anonymous namespace identities, so the strict
link guard held and no XBE was emitted. A compiler virtual file
mapping then kept the original file identity while compiling
the private copy, without modifying the original source file.
Exact baseline link map reproduced except timestamp; candidate
public/private owner and constructor multisets are all exact,
only one added existing external copy import at object level,
all other link arguments/input hashes unchanged except map/output
destinations and compatibility object input56. Static diagnostic
passed all 12 modules,198 constructors,3111 dynamic identities
and23 named roots. The actual R48 private XBE
88095f2b539554f5eb144fc1196606bc824ffd901a52d797d30129984ede4ea7,
ISO 05021f8142184e6cae24a3e89ffacdc385857b901e42c761dcb354135cc539d2,
27 private disc files all identical except candidate XBE.
No private assets, executable or old source published.
Ordinary cold replay of the same independently verified A02 save
is underway. The repository's normal default remains unchanged;
no full-game parity or performance assertion.

### Durable ordinary opt-in, default unchanged

The repository now contains the exact guarded packed-stage copy
branch and a target-specific build rule
`DUKEMP_XBOX_GL1_WC_COPY=1`; unset/0 selects the original branch,
with no additional input or verification rules. The selected
rule checks the exact pinned PBGL memory owner and exact guarded
header, then checks existing PBGL copy and CRT memcpy map owners.
The previously qualified isolated GPU generator accepts only the
exact pre-patch or exact post-patch source hashes. Root generated
both forms and independently verified the output byte-identical
to the qualified 47,844-byte fixture SHA256
2618643068da0612f18f1b86746cc14a5f1415d397ea2aedcc6ba9ef585b5f12.
Fresh pinned target compile (ordinary DXT/opacity/checked capacity/
pressure/shared stage/index/small conversion scope) produced
exact normalized original/unset/explicit0 objects, each41775B
SHA2dec7eacd47a83cee710b5a81e31acfca07b04e5d4aeb485597a66102a0ce337;
ON41902B SHA4f1ed249c5bcafe990142553b7fd914646b84ec4b4e4516cec231c2001b7f539,
same defined symbols and exactly one additional existing external
copy import. Syntax and source fixture equivalence passed.
No held UV/epoch experiment was enabled or changed.

### R48 actual normal A02 cold and sloped-roof progress

Same immutable A02 save copy, actual original title613, Load615,
Play ACK745, F9 prompt1043 then actual A02 ACK953. Settled
submitted1122 with HP47/pistol124/pipebombs9/Nuke1; previous R47
same pose1045 had 296,192 of307,200 exactly matching RGB pixels
(remaining changes confined to actor/animation area). Selected
static HUD24,960, window44,075, wall65,520, and roof16,568 pixels
all exact. Resource1083/1083 complete, GL0, free691 physical pages,
staging27232 bytes/three allocations, no persisted abort.
Distinct ordinary short Ctrl+Right/release/repress and actual
movement traversed to the sloped roof f1338, then to its vent
f1371 with HP7. This proves genuine movement beyond the old gap,
not an independently restored checkpoint. F5 was sent, but the
runner subsequently received an invalid guest display address and
terminated. Last actual resource receipt4093/4093 completed, GL0,
free29 pages; no persisted abort or source F5-completion message.
No specific fault or saved position inferred. Native independent
file metadata on a separate copy returned PASS266, size3568171,
new distinct digest versus the old master. A normal independent
cold replay is underway to establish the actual saved position.
Original immutable A02 master retained unchanged. No whole-game
parity or FPS claim.

### Persisted abort evidence after slope-vent F5 attempt

The separate metadata probe read two identical132-byte terminal
records, PASS266, same3568171-byte readable file /873 reads with
distinct saved-file digest versus the earlier verified master.
That proves file integrity only, not the intended slope save.
A fresh cold copy of the affected disk reported the game's stored
prior-abort receipt before normal startup: reason **pixel readback**,
actual free29 pages, original compatibility hold caller, no
additional detail. Earlier in-flight monitor had ended at the
invalid address; this is the later exact independently recovered
persisted abort, not speculation or a new cold boot failure.
The affected disk and prior intact A02 master both remain unchanged.
The F5 screenshot route needs independent source ownership analysis;
do not infer a texture fault, WC-copy defect or completed F5 save
from timing alone. The next ordinary test uses a fresh separate
copy of the prior intact A02 master, not the abort-bearing disk.
