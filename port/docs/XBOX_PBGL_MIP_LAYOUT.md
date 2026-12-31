# Detached compact PBGL mip metadata proposal

Actual R50 backend census observed a 512-slot texture metadata table
at sizeof(texture_t)=388, requested 198,656 bytes. Each record embeds
12 mip records of 20 bytes, even for a single-level image; these
records describe canonical contiguous level layout (width, height,
pitch, bytes, pointer). Derived on demand from validated 2D dimensions,
level count and format, the proposed private header removes only that
array, retaining the prefix fields and moving the trailing data owner
pointer from offset384 to144. New record148 bytes ×512 =75,776
requested bytes, a 122,880-byte/30-page logical difference. Physical
savings and runtime cost on native hardware are not yet measured.

`duke_mip_layout.h` is a detached numeric function with no allocation,
GPU operation, source game state or storage lifetime. It accepts one
level or the full canonical chain through 1×1 (maximum12 levels),
valid powers of two up to4096, direct bytes/texel1–4 or BC block
8/16 bytes. Both original direct and compressed formulas preserved.
Invalid requests leave output unchanged. Actual independent host O0/O2
trap-UBSan both passed1872 layouts,8340 individual levels and13
rejected controls. BC3 128×128 full chain is21872B; source RGBA
input65536B is *not* the compressed allocation size.

`prepare_xbox_pbgl_mip_layout.py` is a strict, detached generator,
not production wiring. It refuses any source/header except the exact
published fenced DXT owner and exact pinned PBGL texture.h; writes
fresh private output only. It replaces embedded records with checked
live value views and uses the same canonical sizes for allocation,
subimage/readback and mip generation. Palette migration validates
original owned ranges and retains offset via new base owner; original
replacement, free and binding lifecycle not changed. The ordinary
const source table and game asset data are untouched. Generated C
397be71dae2ab45cf6c46c097ad723f0c8ea26865a4e4b4860366a2a3972cc13,
header8af3dcec3ddf5592be296a6eefe8aa18c6dd41be8bd2cfb1f44de868dbb64a55.
Root reproduced actual pinned target O0/O2 compilation using canonical
header via compiler VFS mapping. Current fenced published original
COFF35214/26066B→36225/27696B with compact owner, all35 external
definitions and19 imports retained in each arm.

No mixed private/public header layout may be linked. Before any native
qualification, independently compile and compare every selected public
PBGL consumer (including external replacement owners) against the
same compact header; exact baseline archive/link ownership, legal
error behavior, palette, slab, normal direct1/2/4-byte, BC1/BC3,
rectangles, mip tails, name growth, replacement/readback, close/reopen
and actual physical pages must be verified. The R50 *actual* old DXT
owner is a distinct pinned source SHA2514680e…; it predates two narrowly
published error-exit fences. Do not combine source revisions or use
unsafe prior error behavior in tests. The current generator tests the
published fenced source in both arms only. No ordinary game candidate,
new default, gameplay result, or physical savings claimed yet.

Independent exact actual R50 compile audit: selected replacement
color and array/index C owners plus all13 selected pinned libpbgl
archive C owners (15 recipient TUs total) compile identically after
COFF timestamp normalization under either original or compact
force-included header, and original replay matched their actual
archived/linked objects. This indicates none of those selected
nontexture C objects consume the removed array or moved trailing
pointer. It does not replace native owner-lifecycle tests; private
archive membership and remaining display/compatibility owner source
check still underway.

All remaining selected-recipient checks completed independently:
13 actually linked libpbgl archive members are raw-byte identical to
their on-disk objects; exact original/compact forced header compile
matches all15 selected C recipient objects normalized. Display and
compatibility C++ source dependency lists use public GL/gl.h,
GL/glext.h and pbgl.h only, not private texture.h/state.h; exact old
replay matches their actual normalized objects. Do not force private
header into C++ adapter, whose unrelated local texture_t is distinct.
Independent exact generated value-view helper host O0/O2 trap-UBSan
passed32 checked value/negative cases and8192 immutable bytes each,
including rebased palette migration and prior mipmax1 view.

New detached native direct fixture builds both arms against current
published corrected owners, exact allocator alignment16 and exclusive
35 texture API/12 new query owners and corrected client-state owner.
Actual built baseline XBE6d604129ee026cffb70a098a50f51b88f75a9df55fc7770016a644dfb61b4972,
ISO f7c04b6597206488b8366160851aca935e70a79aa7c277038b870dc13794004e;
compact XBE019d2b44be74f10bda585edefac3312912607f7c9be2f4a4fc3afde796372fd5,
ISO0977199113a6533994b591ff09997de4582f481f33526f3a7e4569e8e7cec84d.
Expected58,146 checks, two cycles, per row20 source mips/63 exact
real readbacks/4834 compared bytes,511 names, four storage checks,
one migration/replacement/automatic-mip and zero errors, actual
census and physical pages to be checked. Original corrected baseline
runs first; if it fails, do not run compact or weaken oracle. Separate
current fenced BC1/BC3 native fixture remains required. No production
link or memory benefit asserted.

Actual initial corrected-owner baseline ran all20 explicit levels,
63 readbacks with4834 compared bytes,511 name checks, four storage
checks and actual migration/replacement/automatic mip each1 with
zero read errors. It held at check28560 in the final census oracle,
not a pixel mismatch. Compact not launched. An exact unchanged
baseline diagnostic rerun captured two equal168B existing census
records: seq42/status1/invalid0/capacity512/current_names511/
default_allocs1/default_payload64/default_physical4096; actual
metadata198656, sampled payload1709, physical24576. Original source
explicitly excludes default from `used` user-generated names; its
separate `pbgl_tex_get_num()` counts default. The originally predicted
512 for census named-user count was therefore wrong. Corrected only
that predicate to511 AND one actual default allocation with64B payload;
the original positive count512 from `pbgl_tex_get_num()` and all
other exact output/guard/ownership assertions remain. No baseline
check is skipped. New exact fixture SHA256
badf0b97703331fe0be9e846a532033cc7b4000c97442199c1a534d4bb8fbebc.
Rebuilt matched baseline XBE1bd64a25dc8996aa8cba2be0f90eb5b61b986b3fd8e79a297fed4d4f07071a61,
ISO364a8a84be4b50426399d9ea2dc9af95ec86fdb3276a2bd6342aed9f8f85e589;
compact XBEf413a05e9cab27c332159256e8dbe676fbd28cc7690777dd777d2fb8277b6654,
ISOc0bf83a6546c4b1894d9b9e209e3d9f5baa16c34a88ea8682d8ddf894ca96ad5.
Original corrected baseline running first; do not run compact until
actual corrected baseline PASS.

Actual corrected baseline PASS58146, terminal seq2/status1/hold0,
two complete cycles, all expected per-row direct checks and no errors.
Original 512-entry metadata198656 in both cycles. Sampled texture
payload1709 and1701 due normal sampling cadence after reopen, physical
24576 each. Actual before/open/full/delete/close free pages:
cycle0 16192/14558/14473/14478/15812;
cycle1 15812/14478/14473/14478/15812. Do not equate sample payload
across different cycles or startup allocator footprints. Compact
native arm now running; same-cycle comparison required. Exact
current-fenced DXT detached builder reuses only the matched existing
corrected fixture owner objects with normalized hash pins, original
synthetic DXT test main and current codec. Both arms must qualify
ordinary direct first; no compressed candidate run until its own
current corrected OFF passes.

### Actual matched direct native PASS

Both corrected native arms returned two byte-identical terminal212B
receipts with 58,146 checks, hold0, two complete cycles. All126 direct
readbacks/9668 exact bytes,40 explicit mips,1022 names,8 storage checks,
two each replacement/migration/automatic mip and errors0; actual
per-cycle census payload1709/1701 and physical24576 identical across
matched arms. Original requested metadata198656→75776, exact30 logical
pages. Observed actual net free physical pages at full capacity:
baseline14473→compact14521 (+48), after-delete14478→14526 (+48),
close15812→15860 (+48). First equal before/open16192/14558. Warm second
cycle same full/delete/close results, both open cost1334 pages; actual
allocator retention/growth history explains why absolute observed net
change is not identical to requested metadata size. No universal
campaign or physical-console claim. Both test arms passed actual
original direct paths including slab→dedicated palette migration.

Current fenced BC1/BC3 detached fixture build reused the exact already
qualified texture/allocator/corrected-state objects. Actual exclusive
35 texture API/owners,21 allocator,32 corrected state code/data and9
readonly definitions plus15 imports verified; old preliminary builder
check incorrectly used readonly count as import count, corrected to
actual independent state-owner contract before native. Baseline XBE
68ce85aa0963883886c9a96446d1312abd3c0483eeaa40c43bcf14394906e8b6,
ISO1c084445a0c9853387ee7aae650ac245c466297e63ef47ae66c8fee24874bb6c;
compact XBE3fad828a2f91a7c4945473ce5783ed52048ab2f9a3ad13addcd1f4844ab1ea5f,
ISOb65669b9bb58512115076e7fd14a6d5f8db0b8570207446e7e0fa69353f1407f.
Actual current corrected compressed OFF qualification in progress,
compact BC test remains pending. No ordinary compact activation yet.

Actual current fenced corrected BC baseline and compact both PASS330.
Both 92-byte receipts are byte-identical to one another and prior
approved synthetic fixture; SHA256
554b32ef0d12d46157e590bb0878f2a212ba907ade2d75d70faf2b6c21128ea9.
112 actual framebuffer RGB comparisons, maximum difference0;
16401 encoded/upload blocks, four mips, two updates, eight deletes,
zero GL errors; actual direct backing1,048,576B vs BC3 262,144B,
free14554→14298 and14490→14554. Actual texture owner map adds exactly
two private functions (`_duke_tex_mip`, `_duke_mip_layout`) and removes
none. With matched direct PASS58146 and measured48-page net headroom,
this qualifies the detached compact owner for a separate normal
opt-in trial, not default activation or whole-game completion.

### R53 isolated normal trial, compact vs current fenced owner

Private exact R52 baseline replay equals the original complete map
except timestamp. Actual original texture source SHA2514680e…
recompiled to identical normalized COFF84bb1c8e…; source delta to
current published fenced full metadata8fe713c8… is exactly two
`_mm_sfence()` calls before existing encode-failure returns. No error
paths deliberately executed. Independent object audit found only
271 bytes in the two specific DXT transfer functions changed, with
all external symbols and other sections, relocation targets/types
identical. Fenced→compact uses exact native qualified objects (both
normal owners renamed identically); original prior inputs preserved,
only actual texture owner link argv22 changes beyond output paths.
Both full maps passed independent existing static audit (12 modules,
198 constructors, exact named roots/entry and original export owners),
plus exact public/private counters. Old→fenced identical all26975
public and5278 private identities; fenced→compact adds only two
private helper names `_duke_tex_mip` and `_duke_mip_layout`. All28
actual runner named addresses and writable extents identical across
all three. PE SizeOfImage5,271,552B/1287 mapped pages each. No mixed
layout consumer: all15 selected nontexture C objects independently
proved exact same normalized bytes under both headers; public-only
adapter/display unaffected. Original allocator/game asset data unchanged.

Private fenced alternative XBEa1c7620f8b2090f4ba2e69bc1894ea90598ad8441cc8cc361b45506863c89723,
ISOeab6cc338d364d4760ef1edbb8cfb4ac917ac996fa1d7a17f79a2a6533bfafcc;
compact XBE8a363b4ac44128b2d9835bf9cbc5bf8df99b6946f708300fbf3b6a89d97b968e,
ISO239928858f5ccda926a4338ca573f27952a16ee853be63f22db6f6cd7c078b92.
27 private disc file hashes identical except XBE in both arms. Current
compact ordinary cold trial from same verified crest master c2d3c08c…
underway. No claim of normal memory gain until measured; no default
activation or whole campaign completion claimed.

### Actual R53 ordinary progression on compact metadata

Cold clone of preserved crest master c2d3c08c… normal title, Load
Game, Play, A01 ACK745, real F9 confirmation/second F9, A02 ACK953.
Actual crest submitted2133 HP47/pistol124/pipe9/Nuke1. Independent
comparison against R52 same crest submitted1650: 282421/307200 exact
RGB pixels; HUD21200/21200 and fixed right building36000/36000,
roof12325/12325 exact; animated smoke/actor/left scene changed.
At matched cap128 with source payload2070964 and GPU physical2170880,
actual R52 metadata49664/sampled free762, R53 metadata18944/free747
or746. This is real smaller metadata but *not* a matched normal-game
physical improvement at that sample: surrounding allocator history
and behavior differs. Do not extrapolate detached +48 universally.

Initial Right300 overshot crest edge and original game restored
ACK1081; genuine neutral settled2263, Right100 then ordinary fresh
Ctrl/Right edges crossed actual gap to round roof submitted2342,
settled upright2365 (HP47 and same inventory). Genuine F5 original
source1086–1093: screenshot128×64, original BMP, four actual live-world
state writes, exact checkpoint row callback marker. Submitted2390
showed settled same rooftop pose and PROGRESS SAVED; original Escape
1094–1099 separate menu thumbnail and menu transition. Last actual
resource6537/6537 GL0, 522 free pages after pause, completed2418, no
persisted abort; during scene final census capacity192, compact
metadata28416 and source payload2436300/physical2547712, sampled
free214 (no same-pose baseline comparison). The prior R50/R52 round
roof attempts did not retain a settled verified save; this is new.
Immutable round master SHA256
975a6ffe5180fe749a1ecbae53cf9de21a955a5bd4c3fd5acb239c59993af4e9.
Separate actual readonly metadata on disposable copy PASS266,
3574248B/874 reads, SHA256
b846a36a8f7a66a8e861274be891cc63984ed8c8b857bc6c3816ba94aa73c321,
FILETIME134431923480000000. Normal independent cold round restore
underway. No claim that compact alone solved prior fault or that
first part completes yet.

Durable normal builder adds explicit default-off
`DUKEMP_XBOX_COMPACT_MIP_METADATA=1`, requiring the exact staged DXT
metadata64 owner and independently qualified normal wrapped dual-color
and indexed-range replacement recipients. It never enables those
options automatically. Canonical VFS mapping is local to private C
owner compilation; no global C++ header/flags. Before actual main
link and after it, the new verifier checks exact canonical source,
layout and VFS hashes; all15 nontexture archive members and both
replacement C objects reproduce normalized original and compact
headers exactly; stock texture complete23 API set covered by selected
35 API owner, no unresolved-only stock member. Actual archive and
three explicit owners hashed pre/post; actual map selects exactly13
archive members, two explicit replacements and no private PBGL
header in C++ dependency files. Root tested pre/post verifier against
actual R53 copied private inputs/map and existing archive, both passed
signature1a623dfe10de28eae55b06ae879164acbd83d1059185f24b07ada91202d1aead.
Full fresh durable normal build is not yet run. Existing strict full
map owner checks remain unchanged.

Actual independent R53 normal cold replay from preserved round roof
master975a6ffe… reached A02 ACK953, submitted2415 showed upright Duke
on the same round rooftop with HP47/pistol124/pipe9/Nuke1. Ordinary
Right150 produced distinct camera/player location2452, two actual
Pig enemies visible on next roof. No new save or part completion yet.

Same ordinary cold round replay continued: Down+Alt at submitted2526
fired once (pistol123), genuine Ctrl+Right edges crossed the parapet
and actual submitted2649 showed lower helipad, three visible Pigs,
original red pickup label `50 AMMO`, pistol173 and HP47. Alt600 led to
submitted2667 HP27/pistol172 and then2685 HP0. Original automatic
restore began, reconstructing original areas/scripts through source1037
but no second A02 connection ACK before the 120s source/presentation
stability guard stopped the guest. Last source1034 and1037 were sound
loading errors; neither is proven to cause the stalled restore. Final
resource10797/10797 GL0, display2688/2688, 195 free pages, no persisted
abort. No enemy kill or part completion claim. Affected disposable
round replay disk SHA256
7f00d7bce80691c9c49a22956db6ec5809a7964772af0adb35645e40c0c4ae46;
pristine round checkpoint unchanged. Ordinary cold replay from that
pristine checkpoint started separately.
