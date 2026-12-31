# Shared allocator retained arenas: native isolated qualification

The pinned target uses the same exclusively selected 16-byte global CRT
allocator. Its actual supported `dlmalloc_trim` and footprint APIs were
tested in a standalone ordinary allocation fixture. No game/texture/sound
data, heap traversal or game state operation is involved.

Both actual native modes passed 162 checks. They allocated 49 genuine owned
buffers (6,295,552 requested bytes), filled every byte deterministically,
verified the live keepers across realloc/optional trim, and verified a fresh
later allocation. Initial footprint was 65,536 bytes; peak 6,488,064 bytes.
Actual free pages before 15860, peak14291.

Baseline after ordinary frees retained footprint6,488,064 and 14,291 free
pages. Trim variant with a real early 4 KiB and middle 96 KiB live owner
returned 0; footprint/pages unchanged. Only after both keepers were released,
actual trim returned 1, footprint 65,536 and free pages 15,860 exactly. This
is 6,422,528 allocator bytes and 1,569 actual physical pages released from
that isolated wholly-free cohort. It does not prove that the real game
can free them with live objects, nor that a per-frame trim would be useful.

No production trim cadence, early reclaim assumption or memory pool change
is enabled. An early-only keeper variant and actual game footprint/owner
lifecycle measurement are necessary before considering policy.

## Native early-only keeper comparison (22:16 ET)

```sh
DUKEMP_TRIM_EARLY_KEEPER=1 port/tests/build_xbox_allocator_trim_smoke.sh \
  /path/nxdk /path/llvm/bin /new/private/out
```

Both variants again passed 162 actual checks. Only the early 4096-byte
owner remains live when all 48 ordinary large allocations are freed.
Both baseline and explicit-trim trial automatically return from peak
6488064 to 65536 allocator bytes and from 14649 to 16218 free pages,
with the early keeper intact. The explicit trim returned 0 while that
keeper remained, and 0 after closing it. This shape is already handled
by the allocator's ordinary free behavior, so a trim-only improvement
must not be inferred.

## Actual normal-entry pressure trim trial (R19)

The separate explicit DUKEMP_XBOX_HEAP_PRESSURE_TRIM=1 game diagnostic
calls the already linked locked public allocator trim only when a new
level-zero texture has a real physical deficit after the existing stage
retirement. It uses the exact expected-mip backing lower bound and
captures a numeric 60-byte receipt of before/after footprint and actual
free pages. No source bytes, texture changes, memory pool change, or
new allocation owner. Default remains off.

Actual R19 original New Game reached the original intro HUD script665.
A 128x128 four-byte expected-mip texture required 22 pages: actual free6
before stage retirement and21 after. The heap trim at the matching
allocation returned **0**, actual footprint reduction **0** and free
pages remained21. Real GL_OUT_OF_MEMORY remained; no first-level control
is established. Preserve this negative result rather than treating heap
trim as a production memory gain.

## Fresh compressed-storage pressure (R42)

R41 actual heap summary showed 3,196,888 free CRT bytes, top338,608
and only90 physical free pages at present410; later genuine compressed
256x128 texture661 failed with8 free pages. Exact whole-VM owner release
means a free-byte or top-size figure alone does not prove that trim can
reclaim any pages. The existing default-off heap-pressure candidate
is factored into one fresh-storage helper. Ordinary direct textures
retain the original minimum2-page threshold and full logical mip size.
For the existing dedicated compressed owner, pass the checked complete
chain bytes after the actual stage retirement and original glFinish;
even a dedicated one-page deficit is real. Only live physical shortage
triggers the existing public locked dlmalloc_trim(0), once per attempted
fresh level zero, no extra retry, no changes to allocator, heap or source
texture. Measure actual footprint before/after and available pages;
independent observations are not an atomic attribution. Zero stays zero.

Numeric exact-source admission fixture O0/O2 UBSan PASS13, synthetic
owner only: one-page dedicated vs direct, no deficit, existing owner,
nonzero level, invalid extent, query failure, direct full chain22p
and compressed full chain6p. Native R42 XBE SHA256
3c54d23056a45183dbf66becfad9623533b2747192a32f3f18bbde11421a5836,
sole platform xbox_pbgl_compat.obj changed, mapped1289 unchanged and
24 prior receipt roots+1 unique ordinary writable heap trim receipt,
12 original modules/198 ctor and ordinary API identities. Actual native
pressure trial still required; default off.

R42 save-HDD copy booted the real original demo002 and briefly showed
actual Load Game focus, but before menu selection completed another
original dedicated BC3 256x128 texture103 failed GL1285 at7 free physical
pages. Last stable heap-trim receipt sampled before the fault was
untouched; the post-reboot fatal copy also zeroed. The real short
pre-abort sampling interval did not establish whether trim ran or
physically released memory; no success or negative trim-return claim.
The preserved independent test save was read by separate native metadata
fixture successfully; menu/attract-demo pressure remains distinct from
file integrity and load behavior. Next separate allocator-threshold
candidate is based on actual native A/B results, not a change to texture
quality or to this optional trim owner.

### R52 isolated ordinary R50 pressure-trim link

Private retained R48 WC owner contained earlier direct-only trim
branch. Replaced exactly its guarded block and inserted the exact
already-published fresh DXT pressure call after the original stage
retirement. All other retained source/diagnostic bytes unchanged;
result source SHA256 f6ffa0850805e3902f7c907dd44a6dbb9f208fb5af43054dc3c31fcbeaf4af4e.
Exact virtual-path OFF COFF replay byte-identical after timestamp
normalization against actual R50 object. ON normalized SHA256
fd821ed0eb47648cabdc7b7b1f0c546b93dd83185e5b48a19086398690b68689.
Only new public definition is 60-byte heap trim receipt; existing
locked dlmalloc_trim and footprint imports retained by established
allocator owner; exactly three expected local symbols added. Original
baseline map replay identical except timestamp. All other68-input
snapshot identities unchanged, only link input56 changes. Generic
strict equal-receipt-set audit correctly reports HOLD on the new
receipt; it remains unchanged. Separate explicit additive receipt
qualification verifies exactly23→24 named roots, all23 previous
writable owners unchanged, same 12 module identities,198 constructor
slots and all original dynamic export identities, same PE entry and
independent constructor manifest; new exact ordinary writable60B
receipt at VA0x46ca30 with expected initial bytes, owner
xbox_pbgl_compat.obj. No omitted roots or other allowances.
Private XBE572d82bd6262bd144c1668d07f48100ac1edecbb52f2df21138f7cc92cf511d0,
ISO e109df495a5d68db6f6eb2586110f0b6adfab56b3d917f16fc4f46338fa705df;
27 private source disc file identities, XBE alone differs. Actual
ordinary run from a new preserved R50 crest save is underway;
no trim gain claimed. Default OFF, no broad source reclaim change.

Actual R52 cold normal run from preserved crest master reached
original A02 ACK953 and actual restored crest frame1650 with HP47,
pistol124/pipe9/Nuke1. Ordinary Right300 moved to edge, fresh genuine
Ctrl/Right press/release jump sequence reached physical round roof;
submitted1774 showed upright player and two visible Pig actors on
separate helipad. No settled new save was made. Subsequent actual
persisted abort was **contiguous vertex allocation**, not DXT:
TID28, stage detail first0/count174/request4192B, old logical288B,
old capacity512B, free_before/released/after0/0/0, prior allocations3;
request requires at least two 4KiB pages. Last valid sampled DXT
heap-trim receipt remained seq0/attempts0 across187 collected samples;
post-reset zero cannot establish no unobserved call, nor any trim gain.
Last valid source reclaim frame1789 had eight actual releases with
98,304B and free21→45; cumulative310/310. Census cap448 and metadata
requested173824, at which proposed compact metadata would save
107,520 requested bytes. Candidate not activated in R52. Affected
R52 disk SHA256 13b735397c0abf0884a272cdee07ed5d6ad1a3072404ad82fe8a17e0cca368d5
preserved, safe R50 crest master unchanged. This is another actual
port memory limit; no whole-game or pressure cure claim.

### Independent optional ordinary stage heap trim draft

R52 actually failed new contiguous stage request4192B with old
borrowed512B and zero pages before/released/after. Existing texture
pressure trim does not cover that branch. Source-only generator
`prepare_xbox_stage_heap_trim.py` accepts only exact approved public
adapter or exact R52 source and creates a fresh private copy; produces
public4f75dfa4431f2273da741b82ade64ce45b028a3497cb6e597c456af636fed7dc,
R52 retained53aaeeacbcfecaf25ed1fc66fc9a33b990ca4ce042957ebe702e56e083222ef7.
Requires existing checked capacity, stage pressure, shared slab and
heap trim. No held epoch/UV mode; no additional eviction or retry.
After original completed fence and actual ordinary old-owner release,
only a genuine failed slab borrow before the one existing dedicated
allocation is eligible for the same checked public locked dlmalloc_trim
rule if actual page deficit; new distinct 68B ordinary stage receipt
records attempt and measurements, not allocation success. OFF exact
normalized original replay and pinned O0/O2 compiled by independent
helper. New source not wired or activated; exact-source synthetic
positive admission/order mock and legal high-headroom native fixture
still to be materialized and verified independently. R53 actual
compact round roof save has succeeded without this draft; no gain
promised or whole-game performance claim.

R53 exact compact ordinary cold round replay gave positive measured
**existing texture-only** heap pressure trim at elapsed301.322s:
sequence2, attempt1, resource353, need43 pages, allocator footprint
34062336→32358400 bytes (1703936B /416 pages), physical free30→447
(+417 observed pages), trim result1. Existing source reclaim cumulative
786/786; last6 releases sampled free195→220. At final stopped replay
resource10797/10797 GL0 and free195, no persisted abort. This proves a
normal-game admission trim in this sampled pressure event, not total
campaign sufficiency or an allocation success inferred from trim alone.
It does not test or activate the separate stage trim draft.

### R54 isolated ordinary stage pressure trial

Independent R53 compact cold round replay resumed the exact pristine
save, real A01 ACK750 then F9 A02 ACK958, upright submitted1339 HP47,
pistol124, pipe9, Nuke1. Real Right120/220 followed by settled1395
and Down+Z200 used original pipebomb and geagle source paths; at1423
pipe count8. No hit/kill claim. Actual checksummed persisted abort:
contiguous vertex allocation, TID28, first0/count759/request18240B,
old logical3248/capacity4096, free before1/released2/after2, prior
allocations9. Minimum five pages, observed post-release two: deficit
three, before contiguous requirement. Affected disposable disk SHA256
9d807d6525f3d6b95a73c9d994e909bd01b4a83266d87de194382468ceb7771c;
pristine round master remains unchanged. This establishes the same
ordinary stage pressure path, now with a larger actual request.

R54 private normal trial replaces only R53 compact argv56 adapter
with exact already-published stage trim generator candidate. Exact
R53 owner OFF replay normalized fd821ed0eb47648cabdc7b7b1f0c546b93dd83185e5b48a19086398690b68689;
ON normalized 2ccc8214a158b73669000acb389f880d1a1737ef69c817dd1273bd1483653bde.
Both independently compiled. All68 input identity rows unchanged;
R53 baseline relink map exact apart from timestamp. Sole additional
public symbol `_duke_xbox_stage_heap_trim_receipt`, ordinary writable
68B ABI at 0x46ca70; only two private stage receipt counters added,
no symbols removed, existing imports unchanged, all constructors and
module identities exact. All28 explicit existing runner receipts
retain identical initial bytes, owners, writable ranges; shifted
addresses re-resolved from candidate map. Separate exact-additive ABI
check 24→25 auto-discovered roots, original equal-set verifier stays
unchanged. XBE SHA256
c00788edad3892e950b7565d12ce1725f34a69ba7e589befe2ddd512d0ba9665,
ISO 08758f76529e7fcdd53d2fdb9cf8c553ee44914f6c5a593fb72e9e250734703c;
27 private disc file identities exact except XBE. Normal cold trial
started from unchanged round save. This is strictly an optional
stage-owner trial, not default activation or proven physical gain.
No held epoch/UV variant, no new retry or artificial pressure.

Detached high-headroom native fixture source is retained as
`port/tests/xbox_stage_heap_native.cpp` (SHA256
ebca6670690299d386dc42db04969b948f2ade641fb27f937fbdbe4f500f46b5).
Both OFF/ON actual targeted links passed exact allocator21, texture23
+12 cache and census, corrected-state32 code/data+9 readonly owner
checks; fixture address0x440b0 in both. OFF XBE575a2b7e5acc…, ON
XBEda676b497f04…. Fixture asserts original borrowed256→dedicated8192
for 4224-byte request, real four RGB reads, 2-page release and clean
close; ample available pages mean ON must record zero trim attempts.
Execution remains pending; normal game trial takes priority. No
positive pressure synthetic run, and no native fixture PASS claimed.

R54 normal actual positive stage trim verified independently: original
cold round replay A01 ACK745, F9 A02 ACK953, upright1155 HP47/124/9/Nuke1.
Ordinary Right120 with complete frames reached rim1186; real Down+Z200
used pipebomb, HUD pipe8 and original geagle return source959. Separate
Z160 genuine detonation source962–968 original scorch, ammo, actor text
and gib scripts; subsequent X160 and continued original presentations.
Stage heap receipt read twice identical at elapsed254.744s: seq2,
attempt1, first0/count828/request19872B, min5 pages, allocator footprint
33734656→32030720 (−1703936B/416 pages), fresh physical0→417, result1.
Later genuine next growth status3 count906/request21760 within retained
24576 capacity, no GL errors, no persisted abort. This is a successful
real pressure recovery and progression, not an identical R53 request.
Completed presents continued to1553; final resource29680/29680,
GL0,464 free pages. No universal physical capacity or full campaign
claim. The independent earlier texture-only trim is a separate owner.

Actual1359 showed upright Duke, HP68/pistol124/pipe8/Nuke1, cleared
visible helipad with blood/debris and dropped ammo. Original F5 on
settled round roof wrote source969–976. Genuine Ctrl+Right two-frame
jump and release crossed to helipad1421, two original `10 AMMO` labels
and pistol144, HP68. No live Pig visible in this cleared area; exact
kill count not verified. Camera repeatedly swept away and later
returned to upright Duke on helipad1506 with same inventory; original
F5 source977–984 completed the screenshot and all four world saves.
Escape985–990 confirmed original menu transition, then guest stopped.
New helipad checkpoint disk SHA256
d495d1c7a4203e92035753f7a88678272c8b26e9acfde3712990b3640952196f;
independent metadata and cold restore pending. Prior pristine round
master unchanged. Camera slow-frame spring instability remains a
source-supported hypothesis: original update clamps dt at .5s; spring
K5 can overshoot beyond .4s, and actual sampled vblanks/presents are
slow, but actual per-frame source clock dt not yet measured. No camera
forcing or source behavior change. First part remains uncleared.

Independent helipad save metadata PASS266 (duplicate132B receipt),
3813797B/933 reads, SHA256
fd2ea5cbd586277ca1534846cdb101d0b4d385c9ada5b49d2a2062557b2a59b1,
FILETIME134431936160000000. Independent ordinary R54 cold restore
from that exact pristine disk: actual A01 ACK745, original F9 twice,
A02 ACK953 and upright cleared helipad2372 HP68/pistol144/pipe8/Nuke1.
Genuine Right one-frame edge gave original `10 AMMO` at2403, pistol154.
Real right and fresh Ctrl/Right jump edges crossed from helipad to
adjacent lower ventilation rooftop2494, settled upright2548. Original
F5 source956–963 wrote actual four world states and thumbnail callback;
submitted2581 `PROGRESS SAVED`, HP68/pistol154/pipe8/Nuke1. Explored
ladder beneath prior helipad roof and returned toward ventilation row;
camera repeated wide sweeps after another actual double jump, no
further position claim. Original Escape966–971 entered menu, stopped
with actual display3373/3373, resource23717/23717, GL0, no persisted
abort, no stage trim attempt in this separate replay. First part not
cleared. New ventilation checkpoint disk SHA256
150febfd4916fbf5fd469eb7804f9b2dfe1de6e6373c24d86fd2388a740444ec.
Independent actual save metadata PASS266 duplicate132B,3813797B/933
reads, changed SHA256
81ecbdac130c9c0f19f5a3606eb902e33202ecb033c5deb9656fd0687e7e2c7e,
FILETIME134431949240000000. Prior helipad master remains intact.
