# Xbox memory and processing efficiency

Owner direction 2027-01-01 00:02 ET: prioritize genuine leaks,
avoidable retained memory, safe reclamation/collection and processing
speed over production scenario traversal until resource headroom is
healthy. Target approximately 50 MiB footprint on the original
64 MiB machine (roughly 14 MiB physical headroom for the total
console profile), not just barely surviving each load. This target
is not yet measured as achieved. Maintain source behavior, asset
quality, original analog audio and gameplay parity. The source
campaign and scenario tests remain required for regression and
completion. No synthetic results or reduction in visual quality.

## Measured frontier

- Original normal current profile: 16 MiB fixed source pool,
  ordinary 2 MiB primary stack, paired native color buffers,
  source-faithful DXT where applicable, existing source-owned
  cache/staging reclamation. Analog output only, digital
  intentionally stubbed. Retain this baseline in comparisons.
- Normal recovered A01 traversal earlier sampled about 3.62 MiB
  minimum free and about 5.02 MiB at the user's live query.
- Separate original-map diagnostic sampled A02 ~4.71 MiB floor;
  Gatoroid ~4.02 MiB; Porkchopper ~2.17 MiB through combat and
  recovery; weapon room ~2.16 MiB at its menu sample; E06P01_A03
  ~0.973 MiB. Distinct scenes, not an exact A/B allocation delta.
- E03P02_A02 first epoch reached only 18 free 4 KiB physical
  pages (72 KiB), with 1,027/1,027 completed resource uploads,
  GL0, and an unexplained restart. The second unmodified
  diagnostic epoch also restarted unexpectedly; an early
  loading sample had two available physical pages, and its
  final completed gameplay sample had 129 pages. The second
  epoch had actual native Right input pairing; no confirmed
  causal input, ordinary death marker, GL failure or persisted
  abort was recorded for the restart. This is a repeat of the
  resource pressure and restart, not a proved reset mechanism.
- Later scene-specific proof must report peak and floor, not
  idle memory alone. Successful reclaim counts alone do not
  establish adequate memory; low free pages are not themselves
  proof of a leak.

## Measurement and improvement sequence

1. Instrument an isolated E03 diagnostic with the existing
   aggregate public memory census: actual kernel statistics and
   the exact pinned allocator's aggregate mallinfo/footprint
   interface. It is default-off in ordinary builds. Compare
   startup, first completed playable frames, same-scene steady
   periods, genuine transitions/recovery and identical repeats.
   This captures categories, not private game objects, and
   must not change allocation policy.
2. Treat physical, VM, pool, image, CRT arena/mmap and other
   aggregate categories as potentially overlapping. Do not sum
   them as independent physical owners. Accept receipt only with
   correct magic/version/size, even stable sequence and exact
   valid ownership/conservation invariants. Keep before/after
   endpoints; independently sampled counters can race. Separate
   invalid/racing samples, prelaunch/second-epoch observations,
   and actual complete normal presents.
3. Investigate source owners: allocation/deallocation and lifetime
   pairs, source-cache reusable versus still referenced bytes,
   whole physical release eligibility, actual retained transient
   staging and original allocator free usable versus fragmented
   memory, and fixed port overhead. Fix demonstrated leaked
   owners with ordinary destructor/cleanup ordering and a narrow
   reproducible valid-input test. Do not use indiscriminate
   frees, forced world eviction, source-state edits, or quality
   changes as a substitute.
4. For processing speed, use separately isolated exact-owner
   source candidates with numerical/render parity and matched
   workload controls. Distinguish completed presents, game
   source time, and host wall time. A faster detached host
   operation is not proof of whole-game or original-console gain.
5. Re-run E03, E06 and representative boss/room scenes from
   original startup, using immutable separate test HDD copies.
   Validate ordinary gameplay, memory floor, clean source
   lifecycle, and source object identity before promoting a
   candidate. Keep the full natural campaign verification
   independent from direct-map diagnostics.

## First aggregate E03 census (2027-01-01)

Actual isolated original-map diagnostic, same 16 MiB source pool,
2 MiB main stack, and render quality; one display observer only.
All listed receipts passed version, stable sequence and aggregate
allocator invariants. Free pages are actual 4 KiB physical pages;
CRT and VM totals overlap physical accounting.

| Completed presents | Free pages | VM committed bytes | CRT footprint bytes | CRT used bytes | CRT free bytes |
|---:|---:|---:|---:|---:|---:|
| 0 | 8227 | 25780224 | 3670016 | 3624872 | 45144 |
| 15 | 490 | 56229888 | 34115584 | 34100184 | 15400 |
| 23 | 117 | 56967168 | 34836480 | 33335864 | 1500616 |
| 143 | 348 | 56160256 | 34021376 | 32904232 | 1117144 |
| 263 | 255 | 56094720 | 33955840 | 32705832 | 1250008 |
| 310 | 56 | 56233984 | 34086912 | 32887256 | 1199656 |
| 430 | 57 | 56233984 | 34086912 | 32093720 | 1993192 |

The latter pair has about 0.76 MiB more allocator-internal free
bytes but almost unchanged physical availability; retention or
fragmentation is distinct from a true leak. At frame 430 the top
free region was only 54,960 bytes; a broad allocator trim is not
established as the solution. Genuine Escape later displayed the
original menu; clean original Quit was not verified.

Independent source audit found a real interrupted-script payload
leak: original `script_entity_e` destructor removes list nodes
without deleting the individually allocated `script_command_t`
payload. Optional `DUKEMP_XBOX_SCRIPT_COMMAND_CLEANUP` is default
OFF. Corrected destruction deletes payloads in the same shared
list order as ordinary completion. Current pinned compiler OFF
matches the baseline normalized COFF exactly; ON only changes the
expected shared list import, preserving constructor identity.
The corrected-only positive-input synthetic host test at O0/O2/Os
and separately linked actual native fixture each passed 1,507,353 checks, 8,191 cohorts and 90,114 returned payloads
and nodes. This is not a measured E03 heap saving: E03's tested
map has no demonstrated script-entity ownership responsible for
its specific pressure. See the separate fixture for native status.

Another concrete port-side accounting mismatch: the original
source manager charges the Xbox sound wrapper only four bytes,
while the worker may retain megabytes of independently allocated
encoded backing. Near E03 frame 310 the worker's aggregate
zero-voice encoded owner count represented about 4.75 MB; by
Escape it had dropped to roughly 63 KB, demonstrating existing
release activity. Source reference eligibility is **not** equivalent
to zero voices. The new optional metadata-only source sound cache
observer is default OFF; actual core and app OFF normalized
COFF exactly reproduce prior owners, and ON compiles both with
only the intended receipt/metadata query and private counters.
The core's module isolation OFF member matches the current member;
its ON app counterpart adds exactly one metadata-only export. No
policy or media data is altered; a normal-source native observation
must qualify the conservative source flags/ref/dependency/current
use test before considering release. An independent synthetic
host proof passed 99 checks at O0 and O2. No live reclaim amount,
quality or speed claim follows from these tests.

The two-owner observer diagnostic independently links with 198
constructor entries, unchanged kernel imports and stack, and all
existing map identities preserved (32,253 to 32,262; only two
new public metadata symbols and seven private counters).
No native eligibility result is claimed until valid receipts are
observed.

### Actual source sound eligibility follow-up

Separate E03 original-map native observer reached the same playable
source path (avatar, camera, HUD, movement). Correct stable 112-byte
receipt values:

| Source handler calls | Available physical pages | Sound owners | Encoded bytes | Unreferenced bytes | Strict eligible owners | Strict eligible bytes | Referenced bytes |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 7407 | 11 | 376977 | 0 | 0 | 0 | 376977 |
| 16 | 35 | 160 | 4864229 | 1533911 | 72 | 1354775 | 3330318 |
| 128 | 185 | 164 | 4991796 | 1785663 | 76 | 1606527 | 3206133 |
| 144 | 72 | 164 | 4991796 | 1785663 | 76 | 1606527 | 3206133 |
| 256 | 252 | 165 | 5022630 | 1823257 | 77 | 1644121 | 3199373 |

At the latter four points source flags/refs/owner and exact sum
invariants all passed; six unreferenced exclusions comprise 179,136
bytes. These are actual source-eligible encoded metadata, **not**
physical pages already returned. Only original source owner release
and existing asynchronous worker cleanup may be considered; referenced
owners remain protected. The last completed frame 262 had 64 free
physical pages and GL0; another fresh startup epoch followed, with no
confirmed causal reset mechanism. Genuine HID moves were delivered;
no causal input blame or successful rescue is asserted. The host
runner was subsequently stopped. No new policy was active in this run.

### Independent cleanup and speed candidates

The already qualified animation per-node flush has now reproduced its
current normalized raw OFF exactly, namespace-isolated OFF member
exactly, and exact previously qualified ON member. An isolated E03
single-owner link preserves all 32,253 map identities, 198 constructor
entries, kernel imports and 2 MiB stack. Actual native comparison
is next; no production memory saving claimed yet. The subsequent
post-set flush candidate has separate positive host proof (147,969
checks each O0/O2/Os) and exact real-path OFF/ON source compiles; it
requires the per-node correction and remains disabled by default.

The separate O2 pure accounting owner has host parity of 379,008
checks at O0/O2/Os. Actual caller OFF is byte-equivalent normalized,
ON changes only one of 63 module members; publicly linked definitions
of four prior port-only arithmetic COMDATs disappear, replaced by six
arithmetic-only wrapper symbols. The original source-policy engine
and scan are untouched, ordinary compiler profile remains unchanged
when OFF. Actual native performance comparison is pending.

Default-OFF pressure retirement draft based on **actual** eligibility
above: only the original MLRU tail-to-head source owner with strict
source guard is retired through its original CI_MEM free callback and
ordinary asynchronous ORDER_FORGET. Original worker ownership stays
live until its own final voice drop/unlink/free; no alternate decoder,
media handling or direct free. Single pending ticket, fresh actual
physical pressure below 512 pages, target 768. The isolated source
positive fixture independently passes 118 checks at O0/O2 with
UBSan trap; actual pinned two-owner OFF equals prior observer ON,
new policy ON compiles. Receipt tracks selected/acknowledged logical
bytes and actual before/after memory separately; this is not yet a
verified physical saving or production activation.

Per-node-only E03 native comparison reached actual playable source,
HUD and completed frames through 298, with 180 free pages at the
last sample and GL0. Early load reached zero available physical
pages; after genuine movement another fresh entry epoch appeared.
No original reset cause or improvement is proved. This is not a
refutation of the per-node cleanup itself; this starting-map
comparison does not establish a previous set cohort to retire.
A separate original transition test is still required. The pressure
retirement diagnostic now links with precisely 33 added identities
(3 public symbols, 30 private), all prior identities, 198 constructors,
original imports and 2 MiB primary stack preserved. No native policy
acknowledgment or memory-saving claim until that isolated run.

## Actual source pressure retirement result, 00:37 ET

Isolated E03 original-map diagnostic (same asset quality, original
source startup). All 112 nonzero first-epoch pressure receipts passed
ticket and logical arithmetic invariants. 77 actual original source
free callbacks and 77 actual worker acknowledgments retired 1,627,765
encoded bytes; no pending ticket or policy disable, strict eligible
pool exhausted. Normal source still referenced and excluded owners
were protected (latest gameplay source census 92 owners, 3,517,399
encoded bytes; referenced 83/3,209,827 bytes; nine excluded/307,572;
strict zero). The earlier source observation was 164 owners/
4,991,796 bytes, 76 eligible/1,606,527 bytes. Encoded logical
retirement is not equal to physical pages returned.

Real keyboard movement moved from the ladder to the rescue-side wall;
actual original Escape menu, Quit selection and Y confirmed. Original
source logged Quit, disconnecting, saving both map states, library
unloads and system shutdown before the expected fresh entry. First
native epoch reached 704 completed frames, no unexpected reset before
this deliberate exit, GL0. Later gameplay still sampled just 16 free
4 KiB pages despite retirement; at frame 704 display had 151 free and
separate teardown census had 2,135 free. The 50 MiB total target is
not reached, and no causal guarantee, full rescue, campaign completion,
or actual speaker-quality claim follows. A measured encouraging
original-lifecycle regression, not an assertion of universally safe
memory headroom.

### Independent allocation attribution and speed work

A separate original E03 diagnostic with both passive Granny binding and
compiled-shader source-cache observers unexpectedly restarted during
first load (last frame16, 121 available pages), reason unproved and no
input. Second epoch reached actual HUD/playable source. Both epochs
recorded 185 completed original binding copies with 184,412 total
requested duplicate bytes and 12,468 maximum per-copy, no invalid
receipts. Late shader 64 original owners, 74 allocs/10 frees, requested
58,108/usable58,480, strict eligible7/5,300 usable; this tiny owner
cannot meaningfully solve 14 MiB target. Prioritize actual larger
owners instead. Separate positive host and target builds qualify
optional guarded code, not runtime speed or memory savings.

Current decoded worker cache independent measured opportunity: at an
actual low-memory point the existing no-voice decoded cache held about
1.5–1.6 MiB eligible backing beyond source encoded retirement. The
separate optional idle cache pressure candidate uses the existing
ordinary no-voice LRU and original decoded owner release; no decoder
or file access changes. Actual positive synthetic host and pinned
app compile passed; native trial is separate. Original source lookup
identity reuse and compatibility metadata shadow/direct modes also
have independently reproduced numeric host parity and exact disabled
objects; shadow must be verified natively before direct, and actual
speed needs matched native workload evidence.

Actual isolated E03 texture metadata shadow mode reached native
playable source and frame200/free269/GL0. Eleven valid nonzero
receipts, latest 1,536 lookups / 1,284 exact shadow hits / 252 misses,
1,536 original authoritative list scans, 18,220 examined nodes, no
mismatch or overflow. Shadow mode itself still scans; no speed gain
claimed. This justifies independent direct-mode native comparison.
Host runner stopped for next memory trial, no clean Quit claimed.

Idle decoded-cache candidate now has independently reproduced pinned
app OFF/ON objects and strict isolated link (32,295 to 32,311 map
identities; only 16 new numeric/worker-private symbols, original
constructors/imports/2 MiB stack unchanged). Current trial adds that
one app owner on the earlier source-pressure profile, in order to
compare genuine decoded retirement against the already proven source
encoded retirement, no changed source assets or other options.

## Broad decoded pressure trial update, 00:47 ET

Actual separate first epoch with 512/768 decoded idle thresholds on top
of the original source pressure path reached frame502, 53 free pages,
GL0. 119/119 actual worker decoded retirements, cumulative9,622,948
logical bytes, source 78/78 cumulative1,568,460 encoded bytes; no
pending disable. These are cumulative release traffic, including
ordinary reappearances in the worker cache, not simultaneous memory.
Genuine paired Right input delivered, then genuine Escape was issued;
an unexpected fresh entry appeared before original menu/Quit
confirmation. No causal reset mechanism is established. Most sampled
individual idle releases did not change immediately available pages,
though some did (e.g. 327168B with 70→150 pages; later second epoch
813204B with 43→242 pages). Sustained release/reappearance suggests
possible decoder work churn and the user's processing goal warrants a
separate tighter threshold trial. Do not promote the broad mode on the
basis of cumulative bytes alone. Original source-only pressure profile
previously completed deliberate Quit, but this broad idle variant did
not establish equivalent lifecycle stability.

The separate default-OFF tight candidate changes only two existing
pressure threshold constants 512/768→128/256; exact previous app
object when absent/0 and same map identities 32,311 with tight ON.
Expanded host broad/tight gate matrix passes 115,235/114,851 checks
respectively at both O0/O2 with ASan/UBSan; actual tight run separately
in progress. No decoder, data, source reference, signal or other owner
change.

Additional Granny texture Third and control/sequence counts are passive
source observations at real successful lifecycle boundaries only. They
may quantify retained metadata and residual controlled handles; no
reclamation or source-state mutation. Texture Third minimum requested
metadata size132 bytes per expired record excludes strings; controlled
wrapper/affector minimum base204 bytes plus 68 per bound track, excluding
shared referenced data. No count-based estimate is a physical allocation
claim. Separate actual native observations are next.

Early real tight-band native E03 comparison: actual idle worker9/9
acknowledged 1,686,296 cumulative decoded bytes, largest selected
813,204 with original kept1,261,700→448,496 and actual free181→380
pages; next genuine sample deactivated at target380. No further idle
retirement observed through completed frame216 (still >128 free).
At f143 actual census409 free vs broad idle345 and source-only81,
CRT footprint33,759,232, used31,530,136/internal free2,229,096;
scene samples are not synchronized identical allocation histories.
Source encoded pressure independently later acknowledged72/72 logical
1,338,653B. This is evidence of actual deactivation and reduced early
churn, not yet proof of overall speed or steady memory parity.

Additional independent current source-profile link: the existing already
published public 128 KiB allocator mapping threshold opt-in, applied once
at native entry, exact OFF/ON compiler proof and single main-owner link
with 2 added receipt/literal identities (all other map identities,
constructors and original source 16 MiB pool unchanged). Old different
normal demo trial failed under pressure; this isolated E03 retry is a
comparison of allocator fragmentation with the earlier source-pressure
profile, not a production recommendation. Native trial pending.

Tight decoded A/B final first epoch: original source/game HUD and paired
Right movement, 543 completed frames and 81 available physical pages
at last display, GL0. 40/40 actual idle decoded retirements cumulative
4,967,090 logical bytes, source75/75 encoded1,457,493. The resumed
low-pressure phase reactivated the idle candidate from earlier
threshold deactivation. Broad first epoch 119/119 cumulative9,622,948
by frame502, though movement/timing histories differ. After genuine
Escape request the tight run also unexpectedly started a new epoch
before original Quit confirmation (source-only previously succeeded).
Thus neither decoded policy is ready for production; tighter mode
reduces observed cumulative retirement traffic, but no causal speed,
reset fix or target-memory claim.

Two further pure CPU candidates have measured source-derived parity:
the exact unloaded id0 cache path (65,741 checks each O0/O2 across both
storage ABIs) for a real observed 1,859 unloaded/2,099 matching items;
and original B-spline pure evaluator extraction into separately optimized
unit (414,721 checks/27,648 positive cases/147,456 bit-identical outputs
at O0/O2/Os, no FP contraction/fast-math). Current target OFF is exact,
ON only expected source owner(s), strict native links keep original
constructor and import identity. Actual native timing and regression
remain required. These are processing candidates, not 14 MiB memory
solutions.

128 KiB allocator trial actual entry accepted threshold (result1),
footprint65,536 unchanged, actual available14,449 unchanged at that
call. Current isolated E03 actual valid census f23 free75, footprint
35,004,416; f143 free159, footprint34,783,232 (arena31,129,528 + mapped
3,653,704), used31,512,088/free3,271,144; f218 free127, footprint
34,914,304, free3,398,056. At f143 source-only pressure comparison
free81, footprint35,098,624. The ~78-page difference is consistent
with a roughly315 KB lower measured footprint but not a controlled
causal proof across independently scheduled runs. The 50 MiB target
remains far away, and later movement/teardown regression pending.

Later 128 KiB threshold original-map trial reached native completed
f367, 60 physical pages, GL0, valid current CRT footprint34,455,552;
source75/75 acknowledged1,542,102 logical encoded bytes. After paired
real Right motion a fresh entry appeared without original Quit, reset
cause unproved. First epoch had a completed display sample with zero
free pages. This does not qualify the threshold for production or
show the target met; keep default prior allocator policy. No changes
to original fixed pool or content. The retained Granny owner observation
is now separately linked on the source-pressure profile that previously
completed ordinary Quit, with only four expected numeric identities.

### Jan 1 01:00 follow-up: actual Granny lifecycle on the earlier clean-Quit profile

The separately linked E03 original-map diagnostic (original source
sound pressure, passive Third texture/control observers, no decoded idle
pressure) reached actual rendered play, paired native Right input and
ordinary Escape -> menu -> confirmed Quit. Source serial637–651 included
Quit, disconnect, both save-state requests, module unload and system
shutdown; only then did a fresh entry appear. The guest was stopped.
Completed display samples reached f467 (display-close f468), min66
available physical pages and GL0; source 78/78 original worker-confirmed
encoded retirements, 1,688,007 logical bytes. Actual teardown census
f468: 2024 free pages, footprint31,916,032, allocated21,952,584,
free9,963,448, top369,728. This is a second confirmed normal Quit, not
campaign completion or a 50 MiB whole-machine budget pass.

Texture Third: actual 113 texture finishes +34 model closes +185 sequence
closes =332 events, pending0, expired37/peak37, 4,884 base requested bytes;
no invalid. This is small, not a multi-MiB memory opportunity. Control
observer actual last first-epoch record: 185 normal opens,150 create anim,
4 release,133 remove,185 sequence closes, residual13 with zero sequences,
peak27 controls/53 sequences, zero-sequence closes1, invalid0. Minimum
13*204=2,652 requested base bytes, binding tracks and shared data unknown.
Original session destruction owns remaining controls/affectors and binding
arrays; no destructor event was sampled before normal shutdown/reset.
Therefore the residual cohort is not proof of persistent leak. Measure
ordinary same-session transitions and total Granny allocation ownership
before changing shared lifetimes.

User target is ~50 MiB whole-console resident use (14 MiB or 3,584 free
physical pages on a 64 MiB Xbox). The actual source-pressure run's early
f143 census had 297 available pages, footprint34,217,984 and live CRT
30,913,080 bytes; these overlapping categories do not add independently.
The target remains unmet at gameplay and load peaks. Keep original game
parity and prioritize MiB-scale owners: exact scoped Granny module usable
allocation accounting and existing source JPEG decode transient ownership
are under analysis. No reclamation/format change on either lane yet.

Separately link the already-qualified exact zero-id unloaded source-cache
fast path onto the earlier clean-Quit sound-pressure profile: all 32,295
map identities equal, 198 original constructors preserved, original
imports and stack unchanged. Private XBE SHA256
`e29a69bddda145b1b908bbcc068d91c548e2578bdcd8246ab641dc9234cbf456`;
ISO `cc8d44b601610d567abb239ea17f1e75f178eaddb11fa40731f2188b8ef8f2fb`.
Actual native timing/completion trial pending; no speedup claimed.

### Aggregate actual Granny heap and JPEG temporary owner measurements

Two independent passive, core-only, default-off options, using the real
existing allocation owners. No source input, decoded media, content,
pointer table beyond the decoder's fixed 4x4 existing typed owners, heap
walk, or allocator/reclamation policy changes.

- `DUKEMP_XBOX_GRANNY_HEAP_MEASURE=ON` observes ONLY the module's
  original scalar/array new/delete owner (the existing array aliases use
  that same owner). On a successful malloc and before its real free, query
  actual SDK usable size through the existing `port_block_size` seam.
  The receipt is numeric only. One nonblocking writer guard and actual
  thread ID: any contention, other owner thread, arithmetic saturation,
  invalid size or conservation failure permanently invalidates the
  observation. It does not wait or change actual allocations. 112B
  named receipt, stable even seq=2*events, invalid0, allocated minus
  freed equals live, alloc_ok minus free_ok equals live_blocks. Live/peak
  usable sizes and cumulative traffic are separate; requested cumulative
  records successful normalized requests, not live requested. libc file,
  SDL and direct system allocations are outside this module owner.
  Root positive actual host fixture at O0/O2/Os ASan+UBSan:
  5,639,064 checks /5,608,620 synthetic numeric bytes/3332 events per
  configuration, 1666 allocations and frees each, exact live zero.
  LeakSanitizer unavailable under this host's ptrace; real lifetime
  reconciliation explicitly checked. Pinned actual target OFF/explicit0
  normalized d9873db4116f522b18ff3f97e2bf3cc10cadd6899ca19dbddf0637c0e1268ec4
  exact; ON/configured 01667658d546eaccacc4c285ba2bd759d2a2e3ceb1572510d8596bdf2082e3a7.
  Actual namespace/archive diff only 085_win32.cpp.obj, three named map
  additions (one public receipt and two private locals); all other 85
  archive members and every original ordered constructor/import preserved.
- `DUKEMP_XBOX_JPEG_OWNER_MEASURE=ON`: original JPEG existing DC/AC
  tables, coefficient/pixel planes; observe their actual successful
  allocation owners, successful scan/transform/convert and original
  cleanup. Observe simultaneous duplicate plane backing only where the
  paired coefficient owner actually exists with equal requested size.
  No coefficient/pixel/name bytes are read or persisted by this observer;
  existing decoder contents and cleanup unchanged. Numeric 208B receipt,
  stable even sequence, valid status1/no reason; individual requested
  and usable totals, peak overlap, actual sampled physical pages.
  Host exact original cleanup fixture O0/O2 ASan+UBSan PASS113 each,
  27 actual malloc/free pairs and zero live. Modeled 512x512 4:2:0
  component shapes peaked at 3,932,160 requested bytes, simultaneous
  duplicate 1,572,864 bytes, not actual game usage. No JPEG decode fed
  to fixture. In ordinary source loader only the existing JPEG path
  triggers decoder; initialization alone does not prove decode. Pinned
  actual target OFF/explicit0 normalized ceb319ee32c0a4f7b3d395eace140191f0008d7cfe5d3a64fbec3ecb4cb1a9c9
  exact; ON/configured 1a8620c9ca210c37d289917042d3089324d22d22a6cd94deeff8591124dd24df.
  Actual p3shared archive only member046_jpeg.cpp.obj changed, all
  95 other members and ordered constructors preserved.

Separate current source-pressure diagnostic links: Granny heap only
private XBE e2ac428a0796253f4c64d55fe41fd8e3c4ff08da92ee7f1c0bdbd05dd807e145,
ISO d69d8dc235720a47eea69846d734ff4dd752cd5c21aaae995cec888c35c15fbd
(32,295→32,298 map identities); both passive options XBE
92738571cc21bd5202bf24fd7275c25e2609b38e87e8346db0581e68e72f2120,
ISO 8bf580767bed138df47732b0db71a230da76bf2e2f8fd375d1fd78e10a2acc09
(32,298→32,313 exactly one public JPEG receipt and 14 private identities,
all old map identities, import names, original198 ctor relocations/order
and stack extent unchanged). No native measurements on these new options
yet. No proposed in-place JPEG transfer or Granny release until measured.

### Native unloaded-cache fast-path comparison (Jan 1 01:10 ET)

The actual single-owner fast-path E03 trial, with the independently
verified source-owned encoded pressure profile, reached f1052 completed
display (f1056 display close), genuine paired Right movement and
confirmed original Quit636, disconnect639, save requests640/641, real
display close and then a fresh entry. Module shutdown log not sampled
for this particular fast candidate; no unexpected reset before Quit.
76/76 original encoded retirements, 1,601,348 logical bytes, no pending
or disabled, no GL error in final completed frame. The earlier baseline
and Granny observer baseline captured full module unload separately.

Source frame-clock and presentation windows before real motion are
independently sampled, no user inputs in comparison windows. Draws/frame
approximately120 in matched windows; frame intervals and actual wall
time vary. Candidate observed 7.17 FPS f80–134 and 8.20 f145–237,
versus earlier slow baseline 2.51 f80–138 and 2.26 f143–240.
However repeat exact OFF baseline (same host, fresh blank HDD, same ISO)
observed 5.39 f86–140 and 6.47 f148–238. In later neutral window the
ON candidate f246–312 slowed to 3.12 FPS while OFF repeat f247–317
was 6.26. Native >400ms clock interval counts: candidate 0,0,22;
repeat OFF 3,1,0 on respective nearby source clock windows. Earlier
baseline boot entry wall97s vs candidate37.7s vs repeat35.5s. This
demonstrates large independent runtime variability, no repeatable
overall speedup from this single small optimization. Keep default off
until controlled repeatable performance result; actual original source
correctness is already qualified. No change to visuals, inputs, audio,
cache eligibility or reclamation.

### Native Granny module cohort, original E03 diagnostic

The genuine original-map play diagnostic with heap/JPEG observers reached
1,486 completed frames, actual paired native Right movement, F10 invoking
original restart handler (rejected by original source in this map context),
then real Escape, standard menu, Quit638, disconnect641, save642/643,
unload644 and actual display-close1486. Then fresh expected entry; guest
stopped. Final original module unload events were not all sampled. Actual
source worker 75/75 encoded retirements, 1,442,367 logical bytes. First
epoch 15 minimum available pages, closed display 1,978 pages; f1486 CRT
footprint32,112,640, allocated23,197,976, free8,914,664. The 50 MiB goal
(3,584 available pages) remains unmet. No reset before intentional Quit.

For 199 validated pre-reset receipts, actual root checked exact event
conservation and valid thread28, no invalid or allocation failure.
Original module plateau **14,997,292 usable bytes across 110,701 live
blocks** (14.30 MiB, ~135 B/block), peak15,284,176 bytes/111,909 blocks.
At original f143 separate CRT census live31,068,872 and footprint34,242,560:
Granny accounts for roughly half of CRT live used at comparable earlier
phase, not a synchronized atomic ownership calculation. Actual original
module allocation traffic before teardown37,589,908 B, freed22,592,616 B.
At pre-reset teardown last observed 4,947,896 live usable/31,434 live
blocks, 37,603,868 allocated−32,655,972 freed =4,947,896. This is a
**10,049,396 usable-byte decline** since the settled plateau, not a
simultaneous exclusive physical memory gain. No final zero sample before
original expected restart; remaining cohort is NOT proven leaked.
JPEG observer stayed exact initialized seq0/calls0 through the actual
first E03 epoch. Thus no observed original JPEG decode in this scene;
not a game-wide claim and no JPEG backing change made.

### Scoped Granny size-class and string pair measurements

Two additional explicit default-off options:
- `DUKEMP_XBOX_GRANNY_HEAP_BINS` requires the already existing module
  heap observer. Reuses the actual existing usable-size result under the
  same nonblocking original writer guard; no new allocator query, pointer
  table, caller trace, or per-owner allocation. Numeric 208B bins receipt
  with sequence/events matching the original 112B heap receipt, valid1
  and both invalid0. Live/peak block counts and usable bytes classified
  by inclusive upper bounds 32,64,128,256,512,1024,4096,16384,65536
  and >65536. All live count/bytes reconcile exactly with actual parent
  receipt; per-class peaks are non-simultaneous and must not be summed.
  Root independent positive host actual allocator fixture ASan+UBSan
  O0/O2/Os, OFF bins each 5,639,064 checks /3332 events; ON each
  5,909,371 checks /3354 events (1677 pairs with zero terminal live),
  all ten size classes and independently checked numeric totals/peaks.
  Actual pinned target existing ordinary OFF raw2317
  normalized d9873db4..., heap ON/bins absent or explicit0 raw4061
  normalized 01667658... exact, bins ON5256 normalized
  2449eea7936d3b8265d30cdf60c45465617f0095b3b507f5d9be8771366e6c3e.
- `DUKEMP_XBOX_GRANNY_STRING_MEASURE`: actual source NewBlock and
  Concatenate allocate independent 12B header and Length+1 text, only
  final Release retires both real owners (static EmptyBlock excluded).
  Numeric observation after genuine construction and copy, before
  original prior Release in Concatenate; query actual block sizes before
  original final delete calls and publish only afterward. No text content,
  names, pointer or internal reference change. 100B independent valid
  receipt; header/text usable, target logical requested12+Length+1,
  exact live/peak/count and cumulative allocation minus free. Actual
  host pointer/layout16 differs from Xbox12 separately asserted. Exact
  original-source synthetic fixture O0/O2/Os PASS176,129 checks,
  256 cohorts, 145,655 text bytes checked, 1280 distinct blocks created/
  released, identical-text separate pointers, shared-copy identity,
  assignment/append and static EmptyBlock preserved. Pinned native
  OFF/explicit0 normalized ab56de48f18fa539eda7358ca56c92152c5063e8260ead589c4eacc244545ada
  exact, ON5933 27068e7ec59d18530de29f3d797907600d7e07a8992a339736aea607142271ff.

Both root CMake exact target objects independently reproduced. Whole
Granny archive only 002_granny_string.cpp.obj and 085_win32.cpp.obj
changed, other84 exact, 198 ordered original constructors and all
original imports unchanged. Separate combined link on previously
qualified source pressure + Granny heap profile 32,298→32,304 map
identities (exactly two new public receipts and four private helpers),
private XBE b9feb62ca43bdfa02e11dfd10bc21e09be94fda979edf64126a605a81629f516,
ISO 228845e82df2a74c6394444caf368a94eb630ff43c50dd1d70c54ae2de4d495f.
Native source measurement pending; no string coallocation/new storage
scheme, interning, or reclamation selected before actual cohort.

### Native Granny bins and string pairs: settled original E03

At actual completed f88, matching module heap/bins seq561874, 110,701
live usable blocks/14,997,292 bytes:

| Usable size upper bound | Live blocks | Usable B |
|---:|---:|---:|
| 32 | 39,265 | 782,460 |
| 64 | 16,877 | 764,492 |
| 128 | 25,628 | 2,371,280 |
| 256 | 20,380 | 4,316,368 |
| 512 | 3,770 | 1,369,464 |
| 1024 | 3,499 | 2,480,148 |
| 4096 | 1,160 | 1,933,888 |
| 16384 | 116 | 859,184 |
| 65536 | 6 | 120,008 |
| >65536 | 0 | 0 |

In that settled first epoch actual 13,370 string blocks (26,740 existing
header/text allocations), header160,440 usable + text344,056 usable =
504,496 total, target requested372,635. Peak528,576 usable/13,878
strings, all valid. Thus existing usable rounding delta131,861 bytes at
settled boundary, not all physically reclaimable. String pair
coallocation is secondary, not a MiB-scale fix. Actual first epoch
reached f186, genuine Right pair, GL0 last completed free27p, original
Escape628 with thumbnail request629; fresh unexpected entry before
original Quit, cause unproved. Root stopped after new entry; no clean
Quit or native release-policy claim for this measurement case.

### B-spline padded arrays and source mip-chain actual scope

Optional `DUKEMP_XBOX_GRANNY_SPLINE_PADDING_MEASURE` (default off,
separate from prior pure evaluator split) observes six original float
arrays only at completed original constructor and original destructor
entry. Counts requested/usable/padding and single logical key arrays
without reading values or content. Destruction note ends ownership just
before automatic member releases, NOT actual physical receipt.
50-word/200B typed receipt, stable even sequence, invalid0, owner thread
unchanged, created−released=live motions, allocated usable−ending
usable=live usable. Root original array positive fixture O0/O2/Os,
577,873 checks each, 256 cohorts,490,524 finite synthetic float
values checked,768 motions created/destroyed and actual host frees
reconciled. Actual target OFF/0 normalized
92276677a51e27af7cf2324e8592712477de82dfd9de49acec06166809228531
exact, ON162f740e463caf493106acac09ff9c27a1db10fc77bd8dcc265d442c9bf1eb80,
only original Granny014 object plus existing heap085 in combination.

**Actual major source opportunity:** E03 original-map settled f48
through f186/324, stable 10,901 live B-spline motions, 65,406 owned
float arrays, 10,421,536 requested, 10,888,440 actual usable,
**4,142,380 requested bytes of existing endpoint padding** (380
per motion), zero single-key arrays. Exact 32,703 knot arrays, 10,901
each position/rotation/scale. Actual heap simultaneously nearby
14,997,292 usable, so this is a substantial identified subset of Granny,
not additional physical memory or newly freed bytes. Source storage
optimization under proof: retain three genuinely computed prefix knots
and original rotation arrays/sign continuity, drop two repeated suffix
knots and duplicate position/scale endpoint rows only. Predicted
264 requested bytes per motion or2,877,864 B in this observed cohort,
not measured savings. Preserve original degree0–3 formulas and
boundary/interior sample pointers via exact value-equivalent bounded
scratch, raw array storage only; no approximation, format/data rewrite
or activation until bitwise source numeric and native checks.

`DUKEMP_XBOX_MIP_MEASURE` optional OFF on original renderer source only.
Observe ordinary set, generate, skip and destroy; existing timer genuine
clock before/after source work, includes timing overhead and original
allocation time. Count logical output and actually written pixels
separately (degenerate original branch writes width only), unchanged
original scratch owner, requested source scratch occupancy NOT
additional physical. Host original source O0/O2 ASan+UBSan 3,138
checks each, 11 chains,27 generate/9 skip, exact byte parity and real
9 scratch alloc/free, modeled timing only. Actual target OFF/0
677b41100ec8058a9e2bcde9e82934b3b5ffa3c3dd4a2b791135e56e20e849f7
exact, ONec6cc362782eae1aca814685e1577405f912e484db0bda8ff24ad0fe02b99f88
only original p3shared066. Actual native settled f324 terminal 343
chains,1,235 generate/0 skip, 260,112 logical/260,108 actually written
pixels, 234/234 actual original scratch alloc/free, peak65,536 requested.
Real cumulative gen time29,872us across that interval, negligible
against many seconds source frame-clock wall time. Hold source scalar
mip arithmetic optimization; no original sync/fence/GL state change.

Combined native heap+spline+mip source-pressure diagnostic 32,298→32,312
map identities, exact added scope, original198 ordered constructors,
imports and stack unchanged. Private XBE
d25f51976594375682393884f8461089a03e113a539332f74e320bce6e99f86c
ISO3a58cf9c8d36ba5b603e1d1bac7e3fef6629853fc1b47da43d5041934248dc04.

### Ordinary source heap size-class observation

New independent default-off `DUKEMP_XBOX_MEM_SYS_SIZECLASS_MEASURE`.
Uses original ordinary mem_sys allocation wrapper's already queried
usable size after real alloc/realloc and before real free, no extra CRT
query/pointer table. Original source call/order/byte accounting retained;
failed or ambiguous zero-size realloc invalidates observation rather
than guessing original ownership. Actual owner thread/contended
observation invalid latch, original accounting cross-check. This is
ordinary source wrapper only, direct VM allocation is outside scope;
>4MiB class is deliberately unclassified (not pool attribution).
Actual host positive O0/O2/Os each19,658,430 checks,19,634,468 exact
synthetic bytes,605 completed events,193 malloc,218 positive realloc,
194 frees. All thirteen size classes and original sum exact, no forced
failures or changes to source behavior. Actual configured target
OFF/0 normalized bef53ed8c35e4b1a51c40791b9f641db69d7516b0dd0a23541297af30cb8fb0c
exact; ON3516 b3cd172062ce822d310d237a113d4a960fd2e1a52c0cef6f75936aea3fc85c9c.
Only member039_mem_sys.cpp.obj of prism3d archive differs; all other
62 and original ctor/imports/stack unchanged.
Private source pressure link XBE88d6b93915cb5ddc73fb9e16b0643e3a5656852a7da4bc3a50ac656128c2ec5f,
ISOb5aeb4e0963195231e6c74335ff92ca081ce643967571dda964d8ab4617099f1,
map32,295→32,299 exact one public +three private definitions, actual
native measurement pending. No allocator policy or fixed pool change.

Spline/mip trial first epoch actual f403 display-close, paired native
Right before real Escape, menu, original Quit636, disconnect639 and
save640/641, then expected fresh entry; stopped. At close f403
1,888 available physical pages and CRT footprint32,464,896/used22,698,520;
minimum completed display during load0 pages. Last actual heap before
restart14,436,500 usable/109,411 blocks; no intermediate B-spline
destructor sampled in this trial, so no final reclamation assertion.
Last prior mature spline receipt unchanged10,901 motions/4,142,380
padding. Final mip valid terminal362 chains/1,260 generates/0 skips,
261,817 logical/261,813 actually written pixels, actual gen30,321us,
239/239 scratch, peak65,536 requested. Actual original source worker
75/75 encoded retirements1,459,131 logical bytes. This confirms
material B-spline opportunity and nonmaterial measured mip arithmetic
in this scenario, not a whole-game performance conclusion.

### Ordinary wrapper actual first epoch (Jan 1 01:30 ET)

Independent original E03 source-pressure + ordinary mem_sys histogram
run: premap approximately 3,708,976 usable bytes/47,884 blocks; settled
f85 7,405,664/57,220, exactly original mem_sys_allocated; owner28,
valid source count, no observer error. Actual f256 7,405,572/57,219;
separate f143 actual CRT used30,892,440/footprint33,955,840 and360
available physical pages. Largest map-growth bin 1–4KiB ~1.26MB:
747 blocks/1,405,492 settled. <=32/64 combined 1,916,304 across
46,684 blocks, >64–128 223,700; 128–256 880,984; 256–512
614,768; 512–1KiB172,068; 4–16KiB419,936; 16–64KiB444,060;
64–256KiB1,328,352; higher classes empty. Actual source held
positions cannot identify object types directly; source hash classes
are a later passive owner candidate, not proven retained memory.
Previous separate Granny heap was ~14.997MB; these observations are
not simultaneous disjoint whole-machine accounting.

Ordinary real Right interaction, Escape, actual Quit637/disconnect640
and save641/642, source display close381 then expected restart; stopped.
At last validated first-epoch teardown 54,189 blocks/5,305,612 usable,
a 2,100,052 B decline from settled original wrapper count, no final zero
sample or leakage proof. Actual display close381 2,087 available
pages, CRT footprint31,653,888, allocated21,038,936; min2 physical pages
during load. Actual source worker73/73 encoded1,415,722 logical.
No unexpected reboot before deliberate Quit. No new allocation/GC policy.

### Conservative lossless spline endpoint storage candidate

`DUKEMP_XBOX_GRANNY_SPLINE_COMPACT_ENDPOINTS` explicit default OFF,
isolated audited Xbox Granny original source overlay; incompatible with
padding observer and separate evaluator split (their assumptions differ).
Retains original three sequentially calculated prefix knots and all
physical rotation value rows including original sign continuity. Removes
only two exactly repeated suffix knots and virtualizes position/scale
endpoint duplicate rows with bounded stack-local spans when required
by original degree0–3 evaluators; direct original arithmetic inside
unchanged evaluator. Original padded logical FindKnot indices and
GetDuration preserved; actual raw value copy sizes and source pointer
advance unchanged, no new parser/format or class layout. Actual position
and scale ChangeBasis operations remain same source math for each
logical sample; rotation loop unchanged. No quality reduction.

Separate independent root exact positive fixture uses original extracted
Sample, original basis math and unchanged original evaluator functions;
finite synthetic values only, no motion file or game data input. At
O0/O2/Os each PASS 23,049,729 checks,2048 mixed degree/empty/shared row
cases,311,808 actual original Sample calls,4,988,928 bit-identical
output components,13,830,144 original-vs-projected span values,
6,144 actual ChangeBasis operations, old370752 vs compact273728
stored float words. No tolerances, signed-zero and boundary/interior
cases; fixture does not claim complete raw parser/game parity.
Actual configured target OFF/0 exact original raw28990 normalized
92276677a51e27af7cf2324e8592712477de82dfd9de49acec06166809228531;
ON26054 bb224fa3e69ebe0bc9043c1bb5cb903f8ceeef8a39053791745f9f98dcb27cd7.
Whole archive only original014 plus previously qualified heap085
module observer changed from stock; all other84 exact. Actual link on
existing heap observer/source-pressure profile 32,298→32,300 identities,
two new private span helpers, all original public/import/ordered198
constructor identities preserved; no game source changed.
Private XBE f3edf04a9190e4d2a47bc50c4b3591ba080590568c7deef2123581008c87ad48
ISO30930b0f6be5b0ea4dd952e66ce271f0ad22de8f960140852e40515e92e8eb9a.
Predicted conservative requested reduction 2,877,864 in measured
10,901-motion E03 cohort; actual physical/runtime comparison pending.
Actual Sample compiler stack frame +368 bytes (112→480) with same
ordinary stack reserve, no heap addition; performance must be measured.

### Passive existing GL1 fence timing (independent option)

`DUKEMP_XBOX_GL1_FENCE_MEASURE=1` explicit default off at private
app build. Time only the already-existing glFinish call before its
existing checked return, split image level0/mip tail, subimage level0/
tail and texture deletion. Same single existing GL call and checked
operation in same order; no state, resource, UV, sync or epoch policy
change. Existing WinAPI QPC and QPF real clock, numerically record
ticks/frequency, return/valid counts and max, sparse publication.
Host exact hook synthetic modeled O0/O2 ASan+UBSan PASS1041 each,128
existing fence+check pairs,256 QPC calls,1 frequency and3 snapshots.
Pinned actual retained/current published source OFF/explicit0 raw38896
normalized c9e8ea74a63a3b04a825b59efec0505486719956829d1a9371ca8548cbd48315
exact, ON42923 d9fe7f8b5c8f40ef40dbd3188f66e1f4520dd8a3425b3613f68e2dfdbe342a7a.
Only existing ordinary QPC/QPF imports and numeric receipt/helpers; no
native performance claim until actual measurement.

Separate passive fence native link on prior source-pressure profile:
32,295→32,300 exact five named identities, all previous names, original
imports/198 ordered constructors/stack unchanged. Private XBE
28ae5404ddb5360a81a8ed265888c02e5b791361146d8d1ab9c45531556c5ce5,
ISO05d45234467ba5058ec586a6dce99b118a4cf5d0f23bdbf133bc2596b1e240ca.
No native timing yet.

### First actual compact endpoint native result (Jan 1 01:33 ET)

Same original E03 source-pressure profile + actual Granny heap owner
observer, conservative compact endpoints enabled separately. Actual
ordinary source avatar/HUD and e03_stats allocation, genuine paired
Right input, completed f145 GL0. Granny live **12,114,620 usable B**
with **110,701 live blocks**, previous original same live block count
14,997,292 B: actual usable reduction **2,882,672 B** (~2.75 MiB),
near conservative requested estimate2,877,864. Reported whole module
peak12,424,880 vs previous15,284,176. Actual valid f23 physical780
free and CRT footprint32,129,024, compared with original earlier
spline+mip run46 free/35,123,200 footprint; prior different actual
heap/JPEG original66 free/35,057,664. Native candidate f143
772 pages, footprint31,817,728; prior heap/JPEG source-pressure
f143 260 pages/34,242,560 footprint. Candidate source encoded
pressure did not need to retire owners by this point (actual receipt
still initialized), whereas earlier original profile did; memory
numbers are independent samples and not all physical delta exclusively
Granny. User 50 MiB goal still unmet (requires 3,584 free pages).
Genuine original menu/teardown and a fresh matched baseline repeat
remain to qualify before promoting beyond explicit optional profile.

### Matched compact-stage1 comparison and separate rotation stage

Stage1 first epoch completed genuine Right movement, Escape, original
Quit637/disconnect640 and source save641/642, display close728 then
expected fresh entry (not an unexpected reset). Actual completed frame
floor620 available pages (2.42 MiB), last normal frame723 free830/GL0,
close728 free2606; no encoded pressure retirement activated in this run.
Actual settled Granny12,114,620 usable vs original same110,701 blocks
14,997,292; last pre-reset Granny11,553,828 usable at first teardown
sample, no final zero or persistent-leak assertion.

Fresh exact OFF original comparison used same original source-pressure
profile plus **only the same existing Granny heap observer**. At early
actual same110,695 live blocks baseline14,995,892 vs compact12,113,220
=2,882,672 fewer usable bytes. f15 actual physical490 vs compact1148,
f23 87 vs780, f143204 vs772 (568 pages/2.219MiB more in compact).
f143 baseline actual CRT footprint34,611,200 vs31,817,728
(2,793,472 bytes lower). At settled f143–164 original heap14,998,108
vs compact12,114,620, same110,701 counts. Earlier source-pressure ON
original actual encoded cleanup is active; compact initial pressure
did not activate. These are real measured same-map samples, different
allocation histories/motion windows, not atomic exclusive physical
attribution or full campaign parity. Memory target not met.

Independent optional second-stage `DUKEMP_XBOX_GRANNY_SPLINE_COMPACT_ROTATIONS`
requires previous compact endpoint option, defaults OFF. It stores
N logical quaternion rows instead of N+5; original ChangeBasis
forward sign-continuity loop and evaluator formulas unchanged, uses
same exact boundary value projection. Original suffix rows are never
sampled, first three duplicates and first logical row have exact same
basis transform/sign continuity in tested finite source shapes.
Root original evaluator/basis numeric fixture extended with near-half-
turn alternating signed orientations: at each O0/O2/Os 22,959,618
checks,2048 cases,311,808 original Sample calls,4,988,928 bit-identical
output components,13,830,144 exact compared spans,6144 original
ChangeBasis calls, **5,696 exact matched actual source logical rotation
sign corrections**. This is synthetic valid finite numeric parity,
not malformed-input or full motion-parser testing. Target actual
configured OFF/explicit0 exact stage1 26054 normalized bb224fa3...;
ON24878 25ce70a162fa8a4f3170f111a8453266c760f2ab4a261354d0fb098b2fdec274;
original fully OFF raw28990 exact. Only original Granny014 differs
from stage1 archive, all map32,300 identities (including prior private
helpers), ordered original198 ctors, import identity/stack preserved.
Stage2 separate XBE649b54f222a10260c0398e36ed69a0575bc4ef6533413ca6995c2be84c2f9e91,
ISO512b236bc11789be70c3edc4a529a6bf1a1278a41af523cebf975c2bf7a4fedf.
Predicted incremental 872,080 requested B on observed full cohort,
not physical until actual native.

Separate optional `DUKEMP_XBOX_GRANNY_SPLINE_CONSTANT_MEASURE` requires
compact stage1, stage2 optional. Passive constructor-complete cumulative
cohort observation only, exact bitwise comparisons of already-owned
logical position/rotation/scale records, no pointer or value output.
Report actual per-channel allocations/rows/requested/usable, empty,
single, bitwise-constant arrays with >1 key, requested one-record
reduction beyond compact logical storage. Signed zero differences
are not treated equal. No storage or basis changes in this observer;
if any destructor has begun the cumulative totals are NOT a live
snapshot. Root synthetic actual owned array host O0/O2/Os first stage
602,614 checks/503,801 exact synthetic values, stage2 550,974/452,161,
256 cohorts/768 creation-destruction pairs each. Target configured
OFF/0 exact stage2 or stage1, stage2 ON27878 norm
84dd4788e81b264869b9e7d3eb3189572fccc356609617c636ae31cde0eb8d36;
stage1 ON29070 4aa71113eca22a0d15d0e89d9eda8aaaff400e0d6631e79db7c544564f97b274.
Only original Granny014 archive owner changes. Native combined stage2+
constant measurement next; no constant channel storage candidate yet.

Combined stage2+constant passive measurement candidate exact link:
32,300→32,305 map identities (two public including exact const array
accessor COMDAT, three private helpers), same original constructor
order/imports/stack, only original Granny014 archive member different
from stage2. Private XBE926314965e26db9ef1fdc4d02baaf8106f678208f21b2dd46faca4120500188e
ISO04ec805ab26c2e086a47f3f71f54e8f236cdce56398f962936c15b6330a8bcd9.
No constant-channel content is output or new source data stored by
observer. Candidate native comparison pending.

### Matched native ordinary teardown reached actual zero

The fresh exact original heap-only OFF comparison completed paired
original Right interaction and genuine menu Quit636, disconnect639,
save640/641, actual f542 display close then expected fresh entry.
The final pre-entry valid module heap receipt sequence854532 had
**213,633 actual allocations =213,633 frees; 36,579,628 cumulative
usable allocated =36,579,628 freed, zero live blocks and zero live
usable bytes**, no invalid/failure. This proves normal Granny owner
cleanup in this E03 scenario, not a universal absence of leaks.
Earlier original actual heap last partial teardown was not a leak.
Optimize genuine live peak, not indiscriminate collection. OFF repeat
min83 available pages, display close1929, original encoded cache
retirements75/75 (1,573,350 logical B). Compact stage1 min620 pages
comparison thus sustained observed improvement, not a precisely matched
physical causal attribution across scheduling histories.

### Separate optional knot-row owner observation

`DUKEMP_XBOX_GRANNY_SPLINE_KNOT_ROWS_MEASURE` default OFF, requires
compact endpoint stage, independent from constant observation. Counts
only existing actual compact knot rows after completed constructor;
duration row0 always retained, determine which other rows are unused by
original three selectors, or bitwise duplicates of an earlier selected
surviving row of equal extent. No original allocation/release/selector
change, no knot values, addresses, names or content output. Count
cumulative constructor-complete cohort; if a destructor has started
do not assert the cumulative counts are all live. Actual host positive
O0/O2/Os each47,893 checks,297 cohorts covering 27 selector triples
and eleven synthetic shapes,16,200 exact unchanged numeric values,
239 eligible synthetic cases; signed-zero distinct, row0 preserved,
equal length not equal contents handled. Actual scoped target OFF/0
exact stage2 raw24878 and stage1 raw26054; stage2 ON27702 normalized
8a8a0c04da3a863454529184cd08b5b39561b8551adb5823acc14d370e8738f0,
stage1 ON28878 87073735418e823e19e62f70230dec5beb857e7d6ce677dc379fc68c531f8714.
Only original Granny014 target archive member changes. No predicted
real savings without a native cohort.

### Actual native stage2 original E03 settled result (Jan 1 01:42 ET)

Compact rotation stage2 + existing module heap and constant cohort
observer. Actual original startup, avatar/HUD and e03_stats allocation,
f64 completed display1068 free pages/GL0, earlier f23 874 free and
CRT footprint31,739,904. Valid actual Granny heap **11,242,540 usable
bytes/110,701 live blocks**, peak11,559,840, no invalid/failure.
Versus independently native verified stage1 12,114,620 with the same
110,701 blocks, **exact 872,080 actual usable-byte incremental
reduction**, exactly earlier predicted requested saving.
Combined against original steady14,997,292 usable, **3,754,752 bytes**
(~3.58 MiB) lower measured module live allocation, unchanged block count.
Original matched OFF repeat14,998,108 difference3,755,568.
No claim this is an equal simultaneous whole-machine physical delta;
the source-pressure low-memory policy did not activate in current initial
stage, unlike original OFF. User target3,584 free pages still unmet.

Actual full passive constant constructor cohort10,901, destroy_started0:
position 326 constant arrays/978 rows, logical additional7,824 bytes;
rotation6/18 rows,192 bytes; scale95/190 rows,3,420 bytes.
Total only **11,436 B** potential logical saving, not material.
Do NOT add constant storage complexity against this evidence. The
separate knot row observer remains queued. Actual movement/ordinary
Quit later to qualify runtime; stage2 still explicit default-off.

Separate knot rows native link (stage2 + heap, no constant observation)
same old identities32300→32305 exact five additions. Private XBE
1e483b6686d515b7a3cca167404ec53343580a4b254f13d52a29c767be0c9e19
ISOe1120f09036e32fd4d4292c985713a57c21fcf0d453a4c101a78bc5dae9d214d.

Stage2 normal original E03 follow-up (01:45 ET): real USB HID Right
down/up paired (PC205), followed by original Escape, menu navigation,
and Y on the genuine Quit dialog. Original source quit637,
disconnect640 and save641/642, actual display close stage5 at frame172
with 2,920 available physical pages and GL0, then expected fresh
entry stage1/7. Last sampled Granny owner before fresh entry was
10,681,748 B on 109,411 blocks; terminal zero not sampled on this run.
The separate matched OFF run did demonstrate exact zero live Granny
storage after ordinary Quit. No inference of a leak or of full-campaign
safety from either stage2 result.

Separate knot/fence combined build uses same stage2, module heap and
existing original fence observation; map32305→32310 with exact five
fence additions. Native trial started only after prior guest stopped.

Actual combined E03 knot/fence native (01:50 ET): original source
avatar/HUD and stats, paired USB Right, genuine Escape/Down/Return/Y,
original Quit637, disconnect640, save641/642, display close stage5
frame231 with 2,814 available pages, GL0 and fresh entry. Granny last
sample before new entry 6,696 blocks/1,117,248 B, not terminal zero.
Stage2 remains an opt-in. Full constructor cohort 10,901, no destructor
started, 4,054 duplicate-eligible: row1 4,053 duplicate rows/98,532
requested/114,924 usable B; row2 1/80/92 B; no unused rows and row0
always retained. Only **115,016 usable B** potential; no knot storage
change justified by this small yield.

Actual original texture-fence observation valid through 832 completed
calls: image0 218, tail445, deletes169; QPC frequency733333333,
elapsed ticks636972514,532464871,82257246 respectively (~1.707 s
cumulative including load/quit), all returned and counted. Between
ordinary samples at t162.902 and185.282 another256 calls took measured
0.382 s of fence-time versus22.38 s host elapsed. These clocks are
distinct and snapshots not atomic; no global FPS attribution. Measure
ordinary draw-path waiting, staging and API return separately before
any behavior change.

### Optional shared hash-table owner observation

`DUKEMP_XBOX_HASH_TABLE_MEASURE` default OFF, scopes only original
vptrhash/vdatahash owners. Store no keys or bucket values. Actual
growth/reuse/empty/destruct entry/return measure real live table
allocation base through existing allocator usable size and original
linked-list counts. Destructor-internal clear does not assert retained
empty. Single-thread receipt invalidates on inconsistency, bounded
14 bins and original ownership unchanged. The diagnostic adds no
reclaim policy. Host ASan/UBSan O0/O2 independently pass21,658 checks,
58 actual malloc/free pairs,113 lifecycle events; explicit terminal
zero; host LSAN unavailable in executor, no LSAN claim. Original two
target raw objects disabled/zero exactly reproduce normalized
7958/3180-byte originals. Independent ON target object hashes
facca37a484d1928bd3a2c67122d6e661562f0b9f08442f42f6cf64741c35def
and e2c41d9355357f5734771474c8cf8e0a07c92a7391565212e06a58b9ccd8284b.
Archive96 members, only086/087 changed, other94 exact. Fresh CMake
configured generated sources to exact helper SHA, macro only two units.
Actual native link map32310→32330, original get_count COMDAT owner
preserved, ctor198/imports89/stack2MiB unchanged, 20 added symbols
all in these two original owners. Private XBE69ddb6fd0fa07b1e4fb597df98755829a6ffa4f784271b543589a8718dbf83c7,
ISO734823c0c992d0d86698aa8c95f2037f09bb97173e815c0ae83f1b7df0fdbf5e.
Native actual observer run initiated after preceding guest stopped.

Native E03 hash initial settled result (01:54 ET): actual original
avatar/HUD/stats, receipt valid same-thread events2,078, live468
table owners/45,888 requested/51,504 usable B, retained empty0,
peak retained-empty only152 B. All per-bin and totals reconcile.
Actual stage2 module11,242,540 usable at110,701 blocks reproduced.
No hash reclamation policy justified in this scenario; actual ordinary
Quit still to observe.

### Optional controlled inactive animation reference observation

`DUKEMP_XBOX_GRANNY_INACTIVE_ANIMATION_MEASURE` default OFF. Original
rst_affector::Notify, only matching explicitly inactive controlled
Kind0 source call after original SetActive(false). Count actual
controller ReferenceCount and LockCount by category, no names,
no playback/ownership change or reclamation; cumulative notification
events not unique objects or current residency. Exclusive unlocked
reference is only an instantaneous observation. Independent pinned
host O0/O2/Os each249,615 checks,16,640 synthetic ordinary matching and
nonmatching notifications,2,080 matched controlled-close events,
89,440 references and43,680 locks. Actual pinned target disabled and
zero exact8704-byte original object; ON10061 normalized
3c95b43f914e1f974ec1b19508bf2af0c80ec7f6021cbc98ee4433f57c8354de.
No runtime measurement or release claim.

Hash actual normal original Quit follow-up (01:56 ET): paired real
Right PC205, original Escape and confirmed menu/dialog, source quit636,
disconnect639, save640/641; display-close frame761 with 2,985 physical
pages and GL0, expected next entry observed and guest stopped. Last
valid hash before new entry events2,420,393 live/45,804 usable and
one retained-empty/76 usable; peak retained only228 B. This makes a
hash-table trim unattractive for this scenario. Granny last sample
10,681,748 B on109,411, no terminal zero sample on this run, separate
matched OFF still demonstrates terminal zero. No new campaign state
accepted from this original -map diagnostic.

### Optional sparse ordinary GL1 draw phase observation (02:03 ET)

`DUKEMP_XBOX_GL1_DRAW_MEASURE` default OFF, only actual ordinary
checked array/index draw path; explicitly incompatible with held
append/UV variants. Counts exact completed draw shapes and samples
first/every16 per kind only. Separate phases: original range and
extent, existing checked prior-draw fence, backing ownership,
existing copy/client bind, backend submission/checked. No added
synchronization, no changed source data or draw behavior. Existing
texture-fence observer remains independent. Original published
texture-meta guards preserved and inactive in exact normal build.
Actual host ASan/UBSan O0/O2 each675 checks,256 synthetic hook cycles,
102 deterministic stub clock queries, five published receipts.
No host GL or FPS claim. Pinned target absent/0 both38896 original;
fence enabled with draw absent or0 both42923 exact; both1 raw48696
normalized4247aa4d1a5617b7d8df7a97b35a75f4ddbc4bba9eb9f35869d26b8e62bf8166.
Combined stage2 plus previous original inactive-Notify source object,
only extra 11 map identities32310→32321; ctor198/89 import entries/
2MiB stack preserved. Private XBE47eec012448369ba82f45b70d12c9214dc8d6ab335ba6b128236ab5a1bbbd533
ISO438cfe2907f5855405bffc3d147cf4a93003e564bd57860d9f4377d09f5120ec.
Native E03 diagnostic underway, also observing prior existing named
fixed-pool counters (no pool source or capacity change). The current
user target remains 50MiB, original 16MiB pool unchanged.

Actual combined E03 trial (02:07 ET): original avatar/HUD/stats,
three paired ordinary Right/jump/attack USB edges and normal
Escape, menu, Y confirmed Quit636, disconnect639, save640/641,
module unload642/ordinary skmod shutdown643. Display stage5 close
frame1229,2,698 pages available GL0, expected fresh entry and stop.
Granny last sampled5,737,928 B/55,274 blocks, no terminal sample.
Inactive Notify zero during sampled active stage, actual shutdown
13 matched controlled Kind0 events, four count2/nine count>=3,
sum38 references, all unlocked, zero count1/exclusive. Not a current
unique owner count; no safe exclusive-reclamation opportunity shown.
Existing fixed-pool first valid 25,020 used /16,751,652 free /544
overhead at startup; later actual receipt valid0 retains prior values,
so no usable active high-water statement or capacity change.

Actual sparse draw final valid134,464 completed, 67,379 arrays/67,085
indexed, sampled4212/4193, no inconsistent counts. Original wait
sampled ticks995328869 +1498969900; total phase ticks1246763370 +
1881285443, frequency733333333. Existing checked completion wait
79.7% of sampled draw interval, copy/bind 2.88%, backing0.19%.
This includes load/game/menu/quit and is not all frame time.
In settled sample interval t79.655→87.197 additional6,144 actual
draws/384 samples, 175.191ms measured wait of205.383ms sampled
intervals (~85.3%). Deterministic sampling may alias workloads;
no causal FPS or synchronization change, held lanes remain untouched.

### Optional original animation registry observation (02:08 ET)

`DUKEMP_XBOX_SKMOD_ANIMATION_CACHE_MEASURE` default OFF, only source
skmod.cpp. Incremental exact numeric owner cohort at genuine create,
successful open/play, ref inc/dec and actual retire transitions. Two
flags consume two proven existing padding bytes, sizeof0x50 and
name/opened/played offsets0x0d/0x4d/0x4e asserted. No change to source
allocation/deletion/refcount behavior, no new registry traversal,
list-count comparison only at actual original flush/shutdown
boundaries. Original default flush and post-set collection unchanged.
Fixture independent host O0/O2/Os each393,343 checks/4058 events,
512 opened/retired ordinary synthetic owner pairs and 32 completed
flush/16 shutdown. Actual target original/absent/0 all39686 norm
16aa906b8f225267c417ae09a5f994131d14bc258d38c20d43ceee3d97c0abb1,
ON44184 norm228a073824425add8b2f1fd0dea6e03d69edc3a116d948b027a76821665bf660.
Fresh CMake generated exact configured source54595 SHA172b35af9b2a6bcdc781e0c206ad75a9e4f72616f007d4201d4535c281eb6d9e,
macro only skmod.cpp. Only original archive001 replaced. Native link
32321→32328, seven added identities same source owner and unchanged
ctor198/import89/stack2MiB. Private XBEc8e21b5ac147b65b952cc0020a3d78b76c5493675a5e073884a550c5fac4bacf,
ISOc76013c75eae210bf1d5c09766798498d2a9a8f7007ce6f0e30da806c4bc0c31.
Actual original E03 diagnostic started after previous guest stopped.

Native actual E03 registry (02:12 ET): valid TID28 settled source
avatar/HUD/stats, 322 actual opened registry entries. At f99,20
distinct played,302 unplayed; after paired genuine Right/jump/attack,
f272 valid322 open/40 distinct played/282 unplayed (247 positive refs,
35 zero), 117 successful source Add operations, no retired entries.
One original flush pair observed 319 entries before/after, one
zero-ref unchanged. These are live registry categories only, not
unique controller payload byte attribution or free eligibility.
Original eager source open failure and opaque-handle presence checks,
borrowed file-name lifetime and load-time basis transform prohibit
substituting a placeholder or deferred disk open. Preserve exact eager
source ownership; pursue original immutable storage equality/owner
packing, not positive-ref eviction or deferred IO. Normal Quit still
being observed.

### Optional registered original entity allocation owner census

`DUKEMP_XBOX_ENTITY_FACTORY_MEASURE` default OFF, two existing
registered game and asset factory callbacks only. Exact pinned i386
layout examination of all273 distinct derived factory types confirms
primary entity_base offset0; existing port new delegates to original
mem_sys_alloc, matching registered kill callbacks retain source order.
Query allocator usable size only on actual successful owned allocation
base or immediately before original delete; count retirement after
actual delete. No pointers, names, type IDs or source-state output.
Host O0/O2/Os each59,974 positive checks,1536 ordinary events,384+384
actual malloc/free pairs. Pinned actual target original/absent/0
325408/38614 normalized exact; ON327918 and38871 norm
0e262770ef9c00a924ec16d021987e4f37c636dc6436bf4f95db3316039c10b1
and1f1510350a43827ce94758c228ea6395fc3c896efc2ce668abda0dab69fdfa64.
Fresh CMake macro exclusively two units and exact generated hashes.
Archive317 original members, only235/253 replaced. Native link map
32328→32332 with four added identities, old ctor198/import89/2MiB
stack unchanged. Private XBE0d355c973286c9e0b26276c53bd8761b6871d3595f7fb43ff4e4c42af57ed047
ISO409dbdf4929f35a17c84355aef85f03bd43d407733339cf0905735c3b3d79383.
No actual factory memory claim until measured.

Registry actual ordinary source Quit follow-up (02:14 ET): actual source
quit636, disconnect639, save640/641, unload client642, original
skmod shutdown643/unload644, display close f574 free2744p GL0, new entry
and stop. **Stage2 actual terminal module heap zero**, valid receipt
alloc=free214936, allocated=freed32,888,432 B, zero live blocks/bytes,
no incorrect owner/failure. Last registry sample before module unload
all322 opened, all322 refs0 with inc=dec409,40 played,282 unplayed;
retirement/shutdown snapshots not sampled. This is not a registry leak
claim; actual module allocation cleanup completed. Inactive13 matched
events, no exclusive reference. No full-campaign completion assertion.

Native registered entity actual original E03 early settled (02:17 ET):
valid685 events, game 397 created/129 retired/268 live,543,760 usable,
peak683,328; asset131 created/28 retired/103 live,262,116 usable,
peak307,876. Total805,876 usable across371 live typed registered
objects. All original allocation/free byte and per-bin counts
reconcile, no MiB-scale eligible mechanism proven. This measures
object shells only, not members' separately allocated backing.

### Optional sparse process frame phase observation

`DUKEMP_XBOX_FRAME_PHASE_MEASURE` default OFF, scopes existing
process.cpp original callbacks. Counts actual complete setup/kill walk,
handler/update and system return by original numeric registration
priority group, actual hardware frame, event/cursor tail and original
final return. Sampling first/every16 frame returns; sparse publish
first/every64. No process identity/name or source state output.
Full elapsed QPC inclusive and residual exactly reconcile; not
exclusive CPU times or proof of genuine Quit outside sparse sampling.
No extra original callback or state mutation. Existing trace remains
unchanged; do not enable desktop trace in constrained memory.
Independent host ASan/UBSan O0/O2 each2,565 checks,191 regular and one
modeled quit return,12 samples,504 deterministic stub queries,
four publications. Actual target raw original/absent/0 10514 norm
015dabe25e4ceadfd21b61f683f8a0f57709200f3f0952686a56ea49872a0c07,
ON17547 norm9b82902806ad59f299e1591b3aa449fd2b6dba22d8ef0c120d1a902653697a2a.
Fresh CMake generated exact7176B source SHA179ad7f7218810c98d8108814c9bba78288a9caf4affa49405a1656b917a8d8d.
Only 009 of63 original prism3d members changed, isolated18134 norm
bfbc957dd539bd13d2f2406bcaaf3fe55084f7efcda4efd591660e36d4709414.
No actual game phase timing yet.

Process phase E03 diagnostic link map32332→32352 (20 added original
process owner identities), then independently exact original normal
boot entry replaces only -map-specific main object. Normal map32351
(only original main-specific symbol delta), unchanged198 constructor
entries,89 imports,2MiB stack, and same privately staged game files.
E03 private XBE1311bee7281ffe94cf32069f61c7070e124c9cb4f631b9f014535e8cdff28404
ISO455b97dfc1d43f8a5d7d6aa3f695379ddb0e2fdbaf675895a828853f399433c0.
Normal private XBEb22c46d651a183726d5b64eac46e4357a6c663d0d8813407b54dc17a53b45ee8,
ISO3b8c1f7b161601fb106c7bc5fd6186a2b58a4e15f2ccc1b93cb19d160031b622;
normal run queued, only original menu and actual controls accepted.
No timing or transition result claimed here.

Entity E03 genuine source F5/F9 repeats (02:23 ET): actual original
quicksave629, state saves632/633 and checkpoint thumbnail callback634.
Standard F9 quickload635, original actual "load last saved point?"
dialog with Y/No, genuine Y. Original source base restored from saved
file719 and stats760, normal avatar/camera748 and HUD756. Real paired
Right after restore. Second genuine F9/Y source map restore847,
avatar/camera876 HUD884, stats restore888. Real subsequent movement
input paired. This qualifies same-session original saved-file restore,
not cold reboot/campaign completion. Actual after second restore
game275/550,660B, asset105/267,740B; created940/395 and retired665/290,
exact count balances. Initial total805,876, second818,400B; original
factory objects not major retained owner. Registry created/opened322
unchanged after reloads. Stage2 actual Granny live11,242,540 (initial),
11,295,468 after first and11,341,812 after second; +99,272B observed,
different settled active histories, no proven leak or monotonic physical
loss. Physical 615 pages first post-restore and ~695 second, variable.
Third actual F9/Y restore underway. No claim about cold reload until
separately verified.

### Optional exact private controller pre-basis value-row equality

`DUKEMP_XBOX_GRANNY_VALUE_SCOPE_MEASURE` default OFF, requires both
audited compact endpoint stages and is independent from previous
within-motion knot/constant/padding observations. On original successful
controller Load, bounded private scope compares actual owned same-channel
same-length logical P/R/S arrays bitwise before original ChangeBasis.
Internal hash only selects candidates; exact equality required;
temporary borrowed references cleared before controller publication or
source destruction, invalidates on scope/thread/capacity failure.
No pointers, hashes or sample values published, no share/free/lazy
disk load or gameplay change. Pre-basis equality is NOT a proof of
post-basis equivalence or current freeable bytes. Host real typed arrays,
O0/O2/Os each226,678 checks/33 scopes/185,116 exact scalar checks;
forced constant fingerprint O0/O2/Os each226,681 checks, same duplicate
99/101/103 rows, duplicate requested10,596/14,576/33,048 B. Unequal
collision cohorts3339/3340/3342 still exact. Independently verified
actual host usable per optimization (not fixed allocator rounding).
Target stage2 bspline absent/0 24878 exact normalized
25ce70a162fa8a4f3170f111a8453266c760f2ab4a261354d0fb098b2fdec274,
ON31568 normd7e816f8e219c55fac0a41fbb82009d68f3bc1afb0b058f9890fc206c1a4c880.
Original controller absent/0 43530 normd23d58ebe7de8f0e0002aa89773e7a16c7bf371dd05f4c334d5c7404cdc65e65,
ON44163 norm6aa82438643487ef9caa649f4d60aed60a74e648b46fda4d19d2c2825e6fc419.
Fresh CMake exact generated29519 and8342B and macro only two TUs.
Granny86 archive members, only014/049 changed versus prior stage2+
inactive owner archive. Native link map32352→32372 replacing prior
separate knot observation with value scope; removed five prior knot
observer symbols including its auxiliary const array Begin identity,
same underlying inline auxiliary method now selected unsuffixed in
same original source owner, no original baseline symbol removed.
Original198 constructors/89 imports/2MiB stack unchanged.
Private diagnostic XBE8b6042089854a9d6c7674af3f881b309faa57e316cd4dd5a99c9aafdcb39ddca
ISO64a5c5709da55df474393a70914aa7a330b75163ea27f649a625c6462a8c67a4.
No native equality result yet.

Third actual ordinary E03 quickload and final Quit (02:27 ET): source
restored original saved world975, avatar/camera1004 HUD1012 and stats
saved file1016; confirmed prior source F5 and three real F9/Y requests.
Post-restore entity shells stable275 game/105 assets, usable550,660
and267,740 respectively over all three repeats. Source registry
322 opened unchanged, four genuine flush pairs. At matched settled
receipt samples after restore1/2/3, Granny11,293,044/11,341,812/
11,390,580 B (+48,768 per repeat, observed retention not proof of
permanent leak); other later active samples reached11,391,252.
Source inactive matches during reloads38, then51 at Quit, no exclusive
ref1; cumulative events, not distinct live owners. Potential source
controlled-affector/sequence lifetime merits existing source map
counts in a later independent ordinary test; no unproven release.

Actual comparable CRT census f909/f1168/f1383 after three restores:
physical617/695/583 pages available; CRT footprint32,104,448/
31,662,080/32,112,640 B; used25,701,544/25,578,328/25,616,808.
First→third active used *decreased*84,736B, footprint +8192B, interior
free +92,928B. Physical floor not monotonically correlated with live
object growth. Original world/menu audio logical retirements and CRT
interior retained chunks overlap; no double counting or generic trim.
Actual ordinary Quit1028/disconnect1031/save1032/1033, display close
f1573 2454 available pages GL0, fresh entry and stopped. Last first
epoch typed factory zero both cohorts: game1209 alloc=free /3,705,436B;
asset526 alloc=free /1,370,040B. Registry all322 ref0 after real
inc/dec667, last sample before module unload, not terminal. Last
Granny sampled10,829,788/110653, no terminal zero sample here; prior
ordinary stage2 actual zero remains proven. No cold reboot claim.
Separate actual value-scope E03 diagnostic started after sole guest stop.

Native actual E03 full VALUE scope (02:30 ET): valid322 successful
private controller Load scopes, no failed/outside/active at settled
snapshot;10,901 motions each channel. P166 duplicate arrays,5,976
requested/7,304 usable bytes; R317 duplicate15,216/19,020; S602
duplicate43,344/45,752. Total **72,076 usable bytes**, only64,536
requested, no collisions. Too small to justify new mutable shared
value ownership. No value sharing/release or disk-lazy plan.
Stage2 ~11.24MB heap reproduced. Real paired Right/jump/attack, actual
normal source Quit637/disconnect640/save641/642 and display close
f995 free2415 GL0, new entry and stopped. Typed factory410/133
allocated=freed, both zero. Inactive13 same matched no exclusive.

Actual original process phase valid settled attempts128→320 over
host144.105→197.811, 12 sampled frames, before input. Total sampled
3,732.907ms: client99 phase8 1,797.680 (48.16%), UI956.227 (25.62%),
end/present458.549 (12.28%), source servers252.326 (6.76%), game
228.047 (6.11%), residual21.944 and remainder18.13ms. Client+UI+end
86.06% of sampled inclusive process time. Separate draw sample delta
arrays12,726/795 samples: original checked wait457.452/550.896ms
(83.04%); indexed10,314/645: wait663.398/826.721ms (80.24%).
Do not add nested sampled clocks or extrapolate deterministic samples
to total FPS. Source client99 world drawn via real hierarchy, original
visibility stamp and render bucket/material/pass grouping already
exist. No proven safe redundant draw removal. Further original
normal New Game timing and controller route remain to verify.

### Optional exact within-controller knot schedule equality

`DUKEMP_XBOX_GRANNY_KNOT_SCOPE_MEASURE` default OFF, audited compact
endpoints, separate from prior value/within-motion/constant/padding
observations. Legitimate original controller Load private scope only:
exact length and bitwise equality of actual live knot float rows;
bounded transient table, no row data/pointers/hashes published,
invalidates on nested/cross-thread/destruction/capacity. Cleared before
publication. No share/free, no evaluator change. Independent host
O0/O2/Os each184,910 checks,65 scopes/97,956 exact scalar checks,
500 exact duplicates in synthetic ordinary owners. Constant fingerprint
variant same exact outcomes (34,180 compares/33,680 unequal collisions).
Separate benign guard cases 2,076/2,079/3,443 checks each optimization,
all real owned rows cleared. Pinned stage2 raw absent/0 24878 exact,
ON30244 normf83b61c6d4f4dfce140af411af4d792ace5c62f3cfac157f55a998a5a17d453b;
controller absent/0 43530 exact, ON44159 norm
adc70047d44e8d93b18e35a864f47c432aed4c5c4a4ab00f5ed9871be2e8f2d5.
Fresh CMake exact scope two source TUs; archive only014/049 replaced
against prior inactive stage2 source. Independently combined existing
already-published Control/sequence and Third texture count owner064
and heap bins owner085 from their separately verified archives, exactly
two more replacements; 84 other knot archive members unchanged.
Actual native link map32372→32378, separate value observation removed,
new same-controller knot scope and existing named receipts only,
198 original constructor entries/89 imports/2MiB stack unchanged.
Private XBE6d018ce0e9be6b107f261d728e1768a25fea8e39463d9778c8fa31b9f7314225,
ISO395b02557331856d65c4552bbb2c074b9cad9b9a53ed30ad87b00cc35c78bc62.
Native E03 diagnostic running. No concrete saving or retirement claim.

Actual full same-controller knot census (02:35 ET): original E03
complete322 successful source Load scopes, zero failed/outside/active,
10,901 motions/32,703 owned knot rows. Actual 4,456 unique vs28,247
duplicates, 1,596,412 requested/1,798,964 usable total; duplicates
**945,112 requested /1,120,756 usable B**, no hash collision.
Substantially higher than within-motion115,016 or value72,076 B.
Potential only, not current freed bytes; immutable knot owners can
now justify a narrow separately qualified typed sharing design with
actual owner refcounts, safe allocation fallback and exact original
Sample/Duration/basis/destructor parity. No raw aliasing, no sharing
activation until original success/error ownership and host/target
fixtures prove it. Current E03 native also includes existing control,
Third texture and heap-bin observers. At source settled initial
Granny110,701/11,242,540 B, control22/sequence53, expired Third37
(minimum metadata4,884 B), valid same-sequence bins conserve aggregate.
Native actual ordinary Right/jump/attack then F5 source saves and
post-save settled valid controls23/sequence53, expired37,
heap110,707/11,244,276. One extra control and six blocks, not
attributed until a controlled repeat. Next original F9 cancel and
confirmed Y reloaded save separates dialog and world lifetime.

Native matched F9 control/Third/bins (02:39 ET): genuine original F5
saved source map/stats; N canceled actual F9 prompt then source dialog
hidden and resumed visible original level. Post-F5/cancel exact same
control23, sequences53, Third expired37, heap110,707/11,244,276,
all ten live bins identical. Two separate genuine F9/Y restores with
original avatar/camera/HUD and stats restored from saved file.
Settled restore1 valid control36/sequences53/Third75, heap111,119/
11,293,044; restore2 control49/seq53/Third113, heap111,531/
11,341,732. **Each actual reload adds 13 controlled owners,38 expired
metadata objects,412 Granny blocks, and ~48.7KB**; first+48,768,
second+48,688 B. Registry opened count unchanged. First ten bins
count delta286/15/74/24/0/2/11/0/0/0, second286/15/75/23/0/2/11/
0/0/0. Signed matched same-seq heap/bin sums exact; metadata lower
bound38×132=5016 B plus actual strings/allocations, binding owner
cohort plausible but no exact per-owner byte assignment or permanent
leak claim. Source controlled owner lifetime and texture metadata
retention now strongly implicated; no direct release or guessed
post-close handle identity. Genuine normal shutdown previously
demonstrated module zero. Earlier physical per-reload variance not a
direct function of the small active allocation delta.

### Optional successful model typed allocation owner census

`DUKEMP_XBOX_GRANNY_MODEL_OWNER_MEASURE` default OFF, original
session.cpp successful ReadSkeleton before normal model publication.
Five typed array cohorts: model Bones, model Meshes, exclusive newly
read mesh Bones and Triangles, per-skeleton-mesh Textures. Known
owner ref1/no locks/owned allocation required; no new locks/refcount
or data output. Real allocation usable minus Count*sizeof(T) is
an upper bound on unconstructed capacity plus allocator rounding,
not exact capacity nor current live bytes. Cumulative successful
model constructions only. Independently host O0/O2/Os each56,274
checks/128 synthetic model shape constructions/6,055 actual
array owners, exact real allocator arithmetic. Actual pinned
session original/absent/0 167610 norm
8b21f402b0a9a999c49cd445cddc8ccb842e7ad3e31810fe7ec38c9d204ad04a,
ON176223 normc0a6393aef5dc337c7ae9d6c258260d204fad68eb47183fe75e5296948a9065a.
CMake scoped to original session owner, generated61394 exact SHA
a806a78c83d8d9dedbcfbfeec6b0149cea9f339e90d3c3965114b518e9c3ab51.
Independent option no runtime measurement or move/shrink policy claim.

Independent compositional target qualification of model census with
existing control/Third session owner: model absent or0 raw169710
norm380a1d6acb18df5480d86021b8b4d80e82ab739f3de45dea57114cee25a81d98;
combined enabled178323 norm186cb78526be48258d38fca3f7c23d9b28709535b33855bb9768ba21160ccf0f.
This is source/target-only qualification, not native activation.

Combined retained trial normal Quit (02:42 ET): source dialog904/Y
then source quit906, disconnect909, save map/stats910/911, client
unload912 and original skmod shutdown913, display close f1000 free2593
GL0, expected new entry and stopped. Last valid control counts
40 controls/0 sequences after actual close, Third expired113
(minimum14,916 B), not terminal session cleanup. Both factory cohorts
ordinary zero: game945 alloc=free/2,807,772B, asset393 alloc=free/
1,023,228B. Registry last135 rows mid-retirement at shutdown, inc=dec581,
not terminal. Last heap5,493,372/52,121, bins next sample later seq
not paired, no invalid leak claim. The original session destructor
retirement is a genuine later boundary; cannot reuse uncertain
controlled identities after sequence closure. Source-safe optional
typed knot sharing is separately being qualified, no activated
candidate yet. Normal original boot profile launched after sole
diagnostic guest stopped, no forced source map.

### Typed immutable same-controller knot sharing (optional)

`DUKEMP_XBOX_GRANNY_KNOT_SHARE` independently default OFF, requires
exact compact stages1+2 and the pinned Granny no-exception core.
Unlike the prior read-only knot census, this is a typed owner change.
Original source knots retain their original allocation extent and all
mandatory allocations occur before any optional descriptor. During
the original private controller Load, track exact equal row counts
and bitwise contents, and only after genuine success install one
counted descriptor per equal group. Each typed row owns a counted
reference; canonical retains its original actual float array, other
independent arrays free normally; final ref releases the canonical
allocation and descriptor. Optional allocation failure leaves that
whole group in its original raw ownership. No change to value arrays,
duration, sample, knot evaluator indices, or basis operations.
No pointer or content is emitted; bounded scope table is cleared at
Load exit, with no sharing between controllers. Scope capacity and
unexpected lifetime/owner guards hold without generic reclamation.

Pinned i386 header layout 76B/align4 unchanged, knot row8B with
Count0 and tagged Storage4, descriptor12B. Original target
`new[]` uses the Granny null-return malloc wrapper; actual Granny
target retains `-fcheck-new`. Fresh CMake full Granny target builds
86 source units with target-wide definition, OFF/ON compared all
raw normalized COFF and isolated archive members: 84 exact, only
014 and049 changed. Raw OFF spline24878 norm25ce70a1… to ON33357
normff40825d…; controller43530 normd23d58eb… to44159 normdc6dde11….
Source artifacts generated exact header5974 SHA3ed3ace11…,
spline30572 SHA3465ba4c… and controller8297 SHA6398c77e….
Independent reproducible detached host test O0/O2/Os each
2,042,198 checks, 74,544 samples, 1,192,704 exact output components,
1,632 original basis transforms, 128 successful/8 unsuccessful
synthetic scopes, 1,304 rows,544 unique,760 duplicates,271
shared groups/632 duplicate physical arrays released,55 benign
optional descriptor declines; all owners allocation/free balanced.
Four separate benign scope guards at each optimization also PASS:
nested 5132, foreign synthetic thread ID5132, early typed
destructor notification5131, capacity11275, all actual ordinary
owned arrays remain raw and release (3/3/3/3075 owner counts).
No default activation. Cumulative native 1,120,756 B gross identified
prior to this source; actual net must deduct metadata and static
scope cost (57,344 B, 14 pages) and compare like-for-like live
heap/physical usage. Root replaces exact two target archive members
in prior retained E03 profile, remaining84 byte-identical. Private
native XBE609dfd12e4cfe24c1007efb6a5fa2883db157cd63039b2123224152f877dec2c,
ISO425d4130f983f7879863c2f0cfc46cef4e2213376d05d276a81dd59337721c49,
map32378→32389, unchanged original198 constructor entries,89 import
names and2MiB stack. Native candidate not yet run.

### Original normal New Game timing and memory trial

Independent from direct-map diagnostics. Original standard main
normal boot (no scenario map) XBE b22c46d651a183726d5b64eac46e4357a6c663d0d8813407b54dc17a53b45ee8.
An earlier normal epoch ended unexpectedly before the second entry;
cause unproved. The second genuine entry ran original title attract
demo E03, actual keyboard Up and Return original Normal difficulty
source604 new 1, original demo disconnect610, source615 e01_intro
allocation, ACK655/spawn656/actual camera658/HUD669. Original story
visible, genuine Return release source673 hide and674 actual TV,
natural TV completion675; no skip, no forced source state. Actual
first campaign world transitioned normally, source777 request,
782 spawn, 785 ACK,786 spawn ACK,789 avatar/camera,794 original
state save,804 HUD,805–810 original sky load. Real submitted frame
695 showed original A01 Duke and HUD100 health/25 ammo. Later original
automatic same-map restore source818 and source1068, ordinary avatar
and camera/HUD reattachment. Native paired Right4/4 received by
keyboard (PC205, zero bad/drop) later during an observed letterbox
period: no claim of a new independently verified movement advance
in this particular repeat. Earlier ordinary A01/A02 gameplay remains
separate proven route; no campaign completion.

Second normal epoch actual phase attempts448→640 included TV-to-map
transition, twelve sampled returned process calls, 2,097.449 ms
inclusive exact sum: client99 59.26%, game18.70%, end16.99%, UI1.78%.
Initial A01 visible before automatic restoration, attempts704→768
four sampled process calls, 2,920.853 ms, client55.16%, UI13.56%,
server10.32%, game10.07%, end8.80%. Small mixed windows, no whole
frame FPS claim and no proven render operation removable. Normal
loading f652 aggregate569 free pages and CRT30,924,800 footprint
(25,898,056 active,4,125,624 allocator internal free); f654 physical
170 pages (~63.34MiB occupied). f710 actual valid display1028 free
(approximately60MiB occupied), later changing due original combat/
restore. 50MiB peak therefore not met; requires3,584 free pages on a 64MiB total. No quality reduction or
new allocator trim assumed.

Actual native typed share initial E03 (03:00 ET), validated closed
receipt with exact prior census: 322/322 successful loads, zero
failed/active/outside/invalid, 32,703 rows,4,456 unique,28,247
duplicates. All duplicate rows freed: 945,112 requested,
1,120,756 usable B. 1,785 shared descriptors,21,420 requested
and usable; zero declined groups. **Actual net scoped reclamation
1,099,336 usable B**, before separately accounting 57,344 B
static scratch and code. Native original settled heap 84,239
live blocks,10,143,124 usable B vs same prior E03 110,701/
11,242,540, exact expected block delta−26,462 and actual byte
delta−1,099,416 (80 B additional allocation rounding/other
allocation difference, no precise attribution). At f144 current
aggregate free1,360 pages versus earlier f143 977 (383 observed
pages more, histories differ; physical gain not assigned solely
to knots). Current CRT footprint30,846,976 vs earlier31,387,648,
different overall allocation histories. For this E03 candidate
real submitted f252 HUD100/25, genuine Right and f362 visible
movement to adjacent ladder, genuine Ctrl/Alt and f378 ammo24;
actual keyboard3 complete pairs, zero dropped/malformed. No
artificial state or injected source result. Native held default
promotion pending continued lifecycle and broader campaign.

### Optional permanently inactive controlled binding owner census

`DUKEMP_XBOX_GRANNY_INACTIVE_BINDING_MEASURE` default OFF, target-wide
for the Granny module, no layout change. Original matching controlled
Kind0 RST Notify sets Active false; no source caller sets it true.
Only active `Affect` consumes the private binding arrays. Retain the
actual control, controller reference, cached duration and all owner
identities. This observation measures only the two original owned
arrays after actual permanent matching notification, and performs
no deallocation, refcount or other object mutation. Counts are
cumulative deactivations, not surviving live owners; a subsequent
normal destructor may already have released the bytes.
Actual pinned target IR for original array<transform> and array<bone*>
shows Begin allocation base directly, no cookie; target transform
64B trivial destructor and bone pointer4B. Validate exact equal
original counts and usable bytes, no object or pointer output.

Independent root full CMake 86 units with the existing inactive
reference observer and typed knot sharing, OFF/ON 84 normalized
byte-identical; only original bone_binding22820→24034 norm
1ea7d9a4007d76ed171faa68b2012d1626c1337566d032ee11bc956ea62794bb
and combined rst_affector10061→12075 norm
30bdd8ef6a7e6ba9c89751460a80a186d81092ce2215fc32886639b5e28acb67.
Combined generated8091 B SHA b046ca78e8f6c90c071406586ead170216684e0d42f6a925787e8a05793a6ab9.
Detached actual original Notify + typed source array host fixture
O0/O2/Os each75,488 checks;128 genuine matching controlled synthetic
notifications,1 empty,127 nonempty,8,203 records,1016 allocations
and frees; all original array pointers, count and contents preserved.
Matching Kind1, uncontrolled, unrelated, inactive repeated cases
excluded by the original source routing. No release policy or
native byte attribution yet.

Native binding-census composition on same typed sharing trial
archive only replaces original019 and050; 84 other archive
members byte-identical. Actual map32389→32399; original
`array<transform>::GetCount` COMDAT selected from 019 instead of
054; independently compared actual disassembly identical (same
count load/return; no code semantic change), prior inactive-animation
receipt now namespaced by module isolate. Original198 constructors,
89 imports and 2MiB stack unchanged. Actual private linked
XBE223b8d47ca39bfa1b20515e2df4745e8610eb0b06909311bbf05b4718d25a4c8,
ISOd912084f867fb30391a98a07372d4f82645750d54c9303e5c21e2a7f641f0058.
Await separate native run after typed sharing lifecycle.

Typed sharing actual F5 and F9 (03:03 ET): original quicksave
source629, source saved map/stats632/633 and original fallback
thumbnail634. Actual F9 original dialog635–637, N genuine hide638/
639 (subsequent resumed world may create another dynamic control).
Second actual F9/Y genuine saved-file restore with original source
avatar/camera752/HUD760 and restored original stats764,
ACK767. f982 real rendered Duke/HUD100/24 ammunition (matches
postattack saved state), subsequent genuine Right reached original
ladder at f1024. No new knot scope during this original reload,
same valid322 closed scopes and exact saved byte counts. Still
separate scenario diagnostic, not cold campaign completion.

Typed sharing scenario ladder validation: after original reload,
actual Right reached foot of original ladder f1024, genuine Up
f1061 mounted/raised pose, subsequent actual paired sustained Up
and f1110 shows Duke at upper opening above previous floor,
unchanged HUD100/24. The bounded frame wait timed out and safely
released keys, but subsequent completed frame establishes real
climb. Ordinary Escape source776, actual Quit dialog782, Y source784,
disconnect787 and source saves788/789; terminal display stage5
at f1397, then expected new entry and stopped exit0. Actual factory
last pre-entry game cohort744 allocated=freed and zero; last
Granny sample pre-entry not terminal (no terminal zero claim on
this trial). This is verified original ladder interaction under
real console input, not a full-route stage completion.

### Optional original PML lookup comparison census

`DUKEMP_XBOX_PML_LOOKUP_MEASURE` default OFF, original sole
64-entry resource FIFO list in `pml.cpp::get_resource`, counts only
existing traversal/hash-matched case-insensitive comparison calls,
actual hit/miss, FIFO insert/evict/close and stable-list repeated
hit ordinal. No extra lookup, pointer/name/content retention,
resource reference or rendering changes. The gross logical saved
entry comparisons of a hypothetical one-entry repeat accelerator
are counted, separate rejected extra probes; no actual CPU-time
benefit or accelerator activation. Original lifecycle and callback
order preserved. Independent target generated33633 SHA
9c9a7eb41c2d7b3e83f0ddc6beafab9232ca6fb2ba76b04c5f2d5d72d5b3042a;
raw OFF/explicit0 49712 norm2ccc53b4…, isolated50956 normbb9fd98a…;
ON55737 norm79214a6e312516e642b02ff9c77f22e7947021c62e5ce8244a4bcdc57a14b1f1,
isolated56993 cf9653e747d56ce5afa67d81cb07b0fa67dcfb204b4d2adc891420dbfdb33948.
Independent actual source host ASAN/UBSAN O0/O2 OFF170322 checks,
ON171825 each, two complete synthetic list lifetimes,1334
lookups,1060 hits/274 misses,56000 scans/40800 case compares,
1058 repeat probes722 same/336 different,26574 hypothetical
gross visits,146 FIFO evictions/128 close removals/274 owners
released,49 font flushes. Synthetic purposely collision-heavy;
no normal game performance claim. Prior frame-phase prism3d
archive only025 changed, all other62 exact; combined binding+PML
private XBE32fe400a27c915721a43f4abde63aa04fccb6065f83d1159ac28edb1927f7154,
ISO17c13955370a474f4728ab0d676ab8a0ded397e6707a835540883affd6f85c5e,
map32399→32420, no removed identities, unchanged198 original
constructors,89 imports and2MiB stack. Actual native diagnostic
launched after previous candidate stopped. No activation by default.

Actual combined E03 native observer (03:11 ET): exact knot
receipt repeated unchanged, 322 closed successful loads,
1,099,336 net usable B. Source initial actual PML census
10,880 calls,10,852 hits/28 misses,191,045 original visits,
10,851 previous-hit probes,4,814 same ordinal matches,
75,098 gross potentially avoided comparisons,6,037 extra
nonmatching probes (69,061 net logical comparisons, about
36.1%; not actual accelerator or CPU-time saving). At source
after first same-map restore PML 25,600 calls,25,572 hits,
453,371 visits,176,406 gross and14,485 extra (35.7% net
hypothetical logical count). One actual list init, no eviction.

Actual original F5 quicksave629/632/633, genuine F9/Y source
restore719, avatar/HUD756, original stats760, ACK763.
Post-F5 stable heap84,245/10,144,940 B → first
restored84,657/10,193,708, **+412 blocks and +48,768 B**;
controls23→36, sequences53, expired Third37→75. The new
valid binding receipt13 matching controlled permanent Notify
events,26 actual owned arrays,516 records. Offsets33,024 requested
/33,180 usable and bone pointers2,064 requested/2,156 usable,
**35,336 B cumulative actual binding usable** measured at that
matching source deactivation boundary. This is 72% of the
nearby aggregate retention delta numerically, not exact live
per-object accounting, since cumulative event owners could later
be freed. Existing inactive reference observer agrees13 matching
events. This justifies a narrow independently qualified optional
release of the permanently inactive private binding arrays,
preserving the control/affector/controller identity and never
reclaiming the controller or changing source public behavior.
No release implemented/activated in this build. Repeat native
measurements and genuine gameplay before any promotion.

### Optional original dstring live-buffer census

`DUKEMP_XBOX_DSTRING_OWNER_MEASURE` default OFF, original sole
`alloc_buf`/`free_buf` and genuine original length header transitions,
one actual source TU. No capacity, growth or pointer stability change;
static shared empty buffer excluded. Report aggregate actual requested
and usable bytes and original logical minimum (8-byte header plus
length plus terminator), not scanning mutable text or exporting data.
Four original request cohorts32/64/128/>128; counts and usable
allocation/retirement conserved, current slack requested−minimum is
an upper bound on capacity savings, never a prescription to shrink.
Exact source merged9167 SHA226f4cbee52193d24c461d97249bba8e1f5edcae9777d59f66dbb831d7a8a3dc.
Root actual pinned canonical Os OFF/explicit0 raw1791 norm
e8e06c6f688dbe61e405cf9c64ae0c663e9bb650f49dfd13588884dc17d054e6,
ON5124 normce9cd3a89482a78caad39cc697ac5f262ba8c040f77cb559667e63d364f410e7.
Separate CMake no-optimization absent/0 raw2941 match, ON8010 valid.
Independent exact original class/methods with real host malloc
O0/O2/Os each198,859 checks,7,176 events,2,136 allocated=freed,
2,904 length changes. Original pointer stability, logical content
and actual ownership preserved in synthetic ordinary workloads.
Native live capacity materiality not yet measured.

Second original F9/Y in same candidate native run (03:13 ET):
source normal restoration, restored stats888/ACK891;
control49/sequence53, Third113; genuine matching controlled
binding events26,52 rows and1,032 records, cumulative
offset usable66,360 and bone usable4,312, **70,672 B**.
Exactly another35,336 B observed at the matching permanent
source boundary independent of allocation history. Settled
Granny heap85,070/10,243,320 (413 more blocks/49,612 B vs
the first restored sample, some actual later activity).
Current actual PML 61,952 calls61,924 hits28 misses,1,082,297
visits, gross421,832−extra35,125=386,707 hypothetical net
logical visits35.73%. Actual name comparisons only61,924,
one per hit; no actual elapsed-time saving yet. Independent
source narrow binding-release candidate is being qualified;
default remains unchanged.

Combined passive scenario ordinary Quit: source901 quit, original
disconnect904/save905/906, unload915, actual ordinary terminal
Granny receipt282,541 allocated=freed, 40,861,740 usable bytes
allocated=freed, zero arrays and bytes before expected new entry;
game factory946/946 zero. Binding census cumulatively39 genuine
matching permanent notifications,78 arrays,1,547 records, actual
99,476+6,452=105,928 usable B (ordinary Quit cohort differs from
the two exact reload cohorts). PML terminal guard invalid4 arose
after an apparent close (65,604 calls,28 insertions,28 shutdown
removed, zero live); earlier valid in-game results remain scoped
observations. Source calls normal `pml_shutdown` from both UI
termination and WinMain cleanup, legitimate second empty close,
which observer currently rejects. No change to source lifecycle
or acceleration activation; terminal observer qualification held
until the repeat-close contract is represented.

## Native resolution, aspect and frame-rate target

User's standing original Xbox port target (Jan 1, 03:20 ET):
up to actual 1280×720, at least sustained 30 FPS, and true
16:9 widescreen (not stretched 4:3), while keeping original 4:3
support, gameplay, appearance and sound parity. 30 frames/s
requires at most 33.33 ms per frame; distinguish actual guest
completed-frame timing, host emulator wall-clock and eventual
physical console qualification. Existing source diagnostic is
640×480, 32-bit color; 720p is not yet qualified. Actual prior
E03 sampled physical free floor928 pages in typed-share trial,
normal first-level load170 pages. Pinned source allocation
budget: each 32-bit color/Z24S8/SDK scanout surface 300 pages
at 640×480 vs900 at1280×720. Current qualified native dual color
selector is only640×480;720p uses original triple. Current dual
480 four buffers total1200 pages vs720 stock five4500, +3300
pages or12.89MiB before other costs. Same observed E03 minimum
would need2372 additional pages (~9.27MiB) just to fit, no
usable headroom; not a measured 720p game result. Do not force
dual720 selector, change fixed pool, sacrifice quality or fake
timing. Actual options source filters 4:3 and current native GL1
2D projection has not yet applied original true-wide helper;
source-owned proper wide camera/frustum, corrected UI/bitmap
proportions and cinema/viewport handling must be separately proven.

Independent standalone real HDTV setting/mode test built from
the pinned SDK and PBGL. Only a private copied test EEPROM;
ordinary public console XC_VIDEO API, preserve unrelated prefs,
set explicit 720p and Widescreen and clear conflicting letterbox.
Actual test initially booted slowly, then main reached real
settings read/write: previous value0, verified actual new
0x00030000, query/save return0, status2 requesting reboot.
No raw EEPROM edit or encoder override. Reboot same test copy
and require actual encoder flag, standard listed 1280×720 mode
and actual native display dimensions before game test. Separately
prepared original E03 game test with only original renderer
default r_mode string switched to 1280×720×32 in a private
test build, no other behavior or source-state changes. Exact
baseline raw rend_if59433 norm4b7503c4…, test same59433
norme97af88a…, isolated original OFF exactly matched current
prism3d:042 actual owner. Only that member changed from prior
typed share game, identical map32389, original198 constructors,
89 imports, 2MiB stack. Mode receipt must prove actual native
720p; default production remains unchanged. This private build
is a resolution-admission test, not a full true-wide solution.

Actual standalone 720p mode admission (03:28 ET): after verified
ordinary preferences and a genuine reboot of the same private
test copy, encoder0x430104 reported HDTV/NTSC-M and enabled720p,
genuine SDK mode list three modes including1280×720×32@60.
Actual XVideoGetMode exactly1280×720×32@60, actual PBKit pitch5120,
120 real completed blank-frame presents, zero GL error, clean
close and runner exit0. Physical free before open16198, opened
11532 (4666 pages=18.23MiB total backend open cost), closed
15265 (separate ordinary HAL fallback retained). This is
real native resolution and display lifecycle proof, not game
rendering quality or a 30-FPS gameplay claim.

First full-game 720 diagnostic (03:31 ET) did not select720p:
original native engine read its ordinary packaged config.cfg
`uset r_mode "640x480x32"`, overriding the test default cvar.
Actual source renderer logged640×480×32 and later actual world
loading. Stopped that wrong-mode private test without pretending
720p. Prepared second private original E03 diagnostic with only
ordinary config.cfg r_mode line changed to1280×720×32, all other
27-file input identities unchanged (same original game and
source test XBE), genuine private HDTV settings copy. Exact
source mode remains independently reported. This changes only
accepted original display configuration, not source gameplay
or memory policy.

Actual original E03 test with 720p configured (03:35 ET): source
renderer selected1280×720×32, native pitch5120; 14 completed
presents, 96 draws and28 uploads. Mode-open physical pages
9144→4874 (4270 pages), versus 640×480 prior mode-open
9147→8209 (938 pages). At present14 physical free444 versus
3780 in the 640 test. Actual original player spawn request and
player script read, but no avatar/HUD; one actual Granny
allocation failure, no persisted abort, then bounded 120-second
source/present inactivity. This is not a playable 720p result.

Native dual720 standalone qualification (03:38 ET): corrected
six-cycle ABBA fixture passed309 checks, including108 RGB/depth
readbacks and12 native presents per cycle, prior-front retention
and clean retirement. Stable720 triple backing used3670 pages
(open11591/closed15261); dual used2770 (12491/15261), identical
closed baselines. Exactly900 physical pages (3,686,400 bytes)
saved with 32-bit color, depth and native 720p unchanged. Native
720 push owner256KiB, 640 owner128KiB. This is isolated GPU
lifecycle evidence, not sustained full-game timing. A private
real E03 dual720 configuration diagnostic is running; no
production default change is implied.

Optional inactive Granny binding-array release (default OFF):
after original matching controlled-state notification sets
inactive and after existing observers, release only the original
Bones and Offsets arrays via Resize(0,false), in original
destructor order. No control, handle, duration, pose or
reference changes; no generic reclamation change. Actual source
fixture O0/O2/Os, OFF120202 and ON103923 checks each, 512
cohorts; 2040 allocations/frees balanced in both arms and
254 earlier array releases ON, original640 Affect calls
unchanged. Full pinned target 86-object OFF archive byte-identical
to the prior measured archive; only exact two original binding
and affector owners differ ON. Private actual game candidate
linked; native reload and sustained gameplay still pending.
Prior measured actual E03 reload cohorts retained35,336 bytes
per reload; this is a candidate, not a measured reduction.

Actual dual720 E03 diagnostic completed bounded observation:
source mode allocation9146→5776 versus triple9144→4874,
exactly900 fewer physical pages from the same two-page
baseline difference. At present14 free1346 versus triple444.
Real source player spawn ACK and entity found at608–609,
source610 original health-powerup script; actual Granny
allocation failures0 and live10,399,124 usable bytes. The
runner stopped after120 seconds without source/present
progress, exit0; no camera, HUD, control or sustained frame-rate
proof and no persisted abort. This advances beyond triple's
actual Granny allocation failure, but does not establish the
cause of the later hold or playable 720p.

Reproducible default-OFF `DUKEMP_XBOX_DUAL_COLOR_720P=1`
build-script option requires existing dual-color core mode
and its explicit wrapped128/256KiB push profile; accepts
existing slab profile whose original requester is disabled
at720. The pinned PBKit generator's two exact checked
720-only seams preserve original 480 and all existing close/
queue checks. Current tracked display memory-census source
is versioned alongside the historical exact generator input;
no broad source-hash relaxation. Production defaults remain
unchanged. Standalone synthetic fixture build in
`port/tests/xbox_dual720/build.sh` uses real source-backed
SDK/PBGL allocation and rendering APIs, no game data.
Current independent build linked, all allocator/texture/
PBKit/PBGL owner verifiers PASS, original fixture display
object byte-identical modulo timestamp. Actual PBKit code/
relocations all match original native-qualified candidate;
only embedded assert source-file path differs. OFF/explicit0
compared across68 COFF sections, exact except source path.
Current regenerated slab and non-slab display variants
compile with original symbols/imports; census OFF means
the macro is absent. New no-slab profile is target-qualified,
not independently native-qualified. Existing 720 linked
game had slab requester, correctly disabled at720.

Actual 480p E03 optional binding release native trial (03:46–
03:52 ET): ordinary original -map diagnostic reached source611
avatar/camera, original HUD at619 and stats626, real settled
frame87; genuine HID Right, two normal F5 saves, two original
F9 confirmation/Y restores and original HUD/stats/ACK source770
and899. First reload sampled before84,239 blocks/10,144,020
bytes, after84,625/10,156,556 (+386/+12,536); second sampled
before84,625/10,156,636, after85,011/10,170,068 (+386/+13,432).
Prior passive trial's +412/+48,768 and +413/+49,612 differ by
26/27 blocks and36,232/36,180 bytes; histories differ slightly,
so this is not an exact whole-heap A/B. Exact same matching
binding cohort observed13 events/26 arrays/516 records per
restore,35,336 bytes per restore (70,672 cumulative after2);
the new narrow release follows that observer. Actual original
Third count75 then113; native motion and both restores worked.
Real Right after second restore, ordinary Escape/QUIT/Y,
source909–923 disconnect/save and normal module shutdown.
Terminal first-epoch Granny receipt valid, allocation/free
259,193/259,193; cumulative39,988,044 bytes both; live0/0,
no allocation failure. Ordinary restart entry observed and
runner clean exit0. This qualifies this narrow release under
the exercised scenario, not complete campaign or 720p.

Optional true-widescreen source geometry diagnostic
`DUKEMP_XBOX_TRUE_WIDESCREEN=ON` (default OFF) is now
reproducible independently of mode admission. At actual16:9,
original camera's horizontal FOV90 becomes106.2602 while
preserving vertical FOV; original 4:3 unchanged. GL1 original
ortho expands the horizontal coordinate extent, dynamic PML
reference becomes960×720 instead of1280×720, and original
nested UI model preview maps its authored coordinates to the
central4:3 viewport and preserves projection aspect. Ordinary
nonrepeating authored images stay centered and unstretched;
repeat scales maintain source UV density. The existing exact
named live black fade material can fill the wider edges even
with a positive clipped repeat span; no arbitrary TV artwork
assumption, no pixel/asset inspection. Existing cinematic bar
heights/animation, HUD lifecycle and camera state unchanged;
actual cinema/TV and widescreen game parity still require
native testing. No unqualified menu mode selection exposed.
Independent root pinned i386 COFF compilation of eleven
original core consumers and exact native window owner:
OFF and explicit0 all twelve byte-identical modulo timestamp
to retained baseline, ON no removed symbols; only existing
port_edges/strncmp imports and private constants added. Fresh
CMake configuration generated exact four patched source files,
selected exactly eleven intended source consumers; platform
owner macro bound to same CMake flag by build script. Root
reproducible detached O0/O2 ASan+UBSan numeric test144 checks
each arm, actual source projections, nested viewport, PML and
bitmap rules; stack-only fixture disables unsupported LSAN
under traced CI. Separate helper source tests passed94 world/
UI,153 nested viewport and1506/1524 bitmap checks each arm.
No native truewide game or sustained30-FPS claim.

Passive exact animation value byte-plane projection (default
OFF, requires the qualified compact endpoints/rotation and
typed knot share profile): current root source exact original
bspline_motion constructor, repeated ChangeBasis, and ordinary
destructor boundaries; counts only, no encoded data, addresses,
source value changes or per-frame sampling. Host O0/O2/Os
each578286 checks, actual source basis bit parity,256 ctor/
256 dtor/768 basis events,1338 typed arrays allocated/freed.
Actual target OFF/explicit0 exact, only original Granny member
014 changes in both full86-object archive and actual linked
native profile; all other85 exact. Actual original E03 480p
camera/HUD/controlled scene and F5/F9 restore tested:
valid receipt10901 motions,10901 actual basis changes,
32703 typed array owners, raw5,075,180B, actual usable5,334,724B.
Exact byte-plane proposal including internal projected
metadata4,859,560, top16-only5,071,440, best4,859,092.
Only **216,088B logical projected reduction (4.26%)**,
position27,436/rotation182,908/scale5,744, before target
allocator/extra representation overhead; pre-basis best
4,855,448 and post-basis4,859,092. After genuine same-map
F9 restore the same live and projection receipt held (cached
unchanged motions). No actual compression or memory gain,
not a practical route to the remaining multi-MiB budget.

Separate fixed-model owner diagnostic (default OFF and
requires existing successful private model owner census):
counts only six original typed array classes: points, normals,
vertex colors, mesh weights, per-bone weights, copies.
No UV/triangle/ray/payload/cookie interpretation or change,
no extra model traversal beyond validated source-owned header
scope. Exact root host O0/O2/Os each139811 checks,128 synthetic
models/29085 actual array allocations, valid typed identity
and allocation conservation. Independent combined retained
Third/control and existing model owner target absent/0 exact;
ON adds one receipt and five original typed Count/Begin
definitions, no removed symbol. Actual full86-unit build only
064_session changes; all other85 native archive members exact,
prior Third/control same retained source. Private native
diagnostic linked exact original entry/198 ctor/89 imports,
pending native run after byteplane. Cumulative successful
model load observations are not live ownership or savings.

Actual byte-plane diagnostic completed genuine original F9/Y
restore source766, subsequent actual presents and movement,
ordinary source quit/disconnect/save. Last first-epoch sampled
receipt still valid while retirement underway (1022/10901
retired, remaining9879); the final zero-live sample was missed
before ordinary restart. Thus no terminal byte-plane or Granny
zero claim for this particular run. Runner exited0 after
ordinary restart; prior separate binding-release trial had
actual zero endpoint.

Actual E03 fixed-model native diagnostic now reached original
avatar/camera/HUD/stats and completed presents. At the initial
settled source sample both observers were valid, 68 successful
original model loads, fixed 897 typed owners requested947,956
usable954,860 (rounding6,904), points/normals/colors each285,124,
mesh weights63,400, per-bone zero, copies36,088. Growing
separate cumulative usable731,948, upper slack363,236
(capacity plus allocator; not known live or freeable).
No multi-MiB opportunity established from these source cohorts.
Existing complete PBGL texture census sampled via actual
named owner: physical1,253,376/payload1,180,600,
metadata18,944, invalid0; sample_event136 vs event140, so
snapshot is earlier than latest counters, not a synchronized
current total or additive to CRT. Further actual settled
samples and normal lifecycle pending.

Optional original controller-owned skeleton bone-array
observation (default OFF) separately qualified. Source only
after exact original completed list Add ownership transfer
and Remove, before original ordinary controller destructor
member teardown; no traversal or retained pointer table.
Measures existing bone array Count×300 lower bound and actual
usable, upper slack combines capacity+allocator, no payload
or object mutation. Destructor-entry cohort is pending real
member teardown, not an actual free claim. Root actual pinned
raw target OFF/explicit0 exact original 23,041-byte canonical
owner, ON27,656, only receipt/imports and existing inline
owner helpers. Host O0/O2/Os each OFF1,642/ON34,000 checks,
64 synthetic controller scopes, 504 actual synthetic skeleton
owners, 252 ordinary Removes and252 ordinary member teardown,
all504 destructors run, conservation and756 actual size
queries ON/0 OFF. No native cohort or saving yet.

Actual fixed/model native E03 same-map F9/Y restored original
HUD/stats and ACK769, subsequent genuine movement, ordinary
quit and restart, clean runner exit0. Cumulative successful
model loads68→103, fixed usable954,860→1,102,564 (+147,704),
growing cumulative731,948→921,740 (+189,792). Near actual
Granny live10,156,636/84,625, not additive to cumulative new
model loads. No freeable large model cohort established.
Actual first-epoch terminal full PBGL texture census zero
allocations/physical and event/sample714, alloc/free357/357;
last sampled Granny before reboot was nonterminal, no zero
Granny claim for this run.

Actual native original controller bone-array census reached
E03 camera/HUD and original frame174. Valid sequence636,
events318, started1 active1,185 original ordinary Adds and
132 Removes, actual53 current skeletons/arrays,1094 bones
minimum328,200 bytes and exact368,588 usable, upper slack
40,388; cumulative830,860 added and462,272 removed. No
large capacity or storage saving demonstrated. Full qualifying
86-object Granny archive only010_controller changed, all85
other actual native members exact. Ordinary Quit pending
during this observation.

Important physical frontier: three actual 480p diagnostics
show a large first-level transition burst (controller f14
free3777→f15 free1670, fixed-model3776→1685, byteplane
f14 3776→f16 1423), same96→108 logical draws and28 uploads
for matched controller f14→15. Nearby controller Granny
usable +2,072,824B and audio encoded +2,306,444,
decoded +1,173,398, ring +131,072; sampled at separate
times, not synchronized or additive physical accounting.
This supports memory pressure as a likely challenge for
720p, not the exact halted call or fault-time headroom.
Actual dual720 f14 free1346 is earlier than late stopped
source state; no proven allocation failure in that dual run.
Original source health precache is part of server first
active c_handler, genuine spawn and synchronous source
teardown, no skip or premature free.

New default-OFF `DUKEMP_XBOX_RENDER_BUCKET_MEASURE`
sparse original-source observer (one sampled outer bucket
per64, publish every256) measures verify, original shader
owner work, decode, vertex/index recache, state and
original hw_flush wrapper plus wireframe/residual.
Nested buckets inclusive, no synchronization or draw/state
mutation and no names/pointers. Root actual canonical target
OFF/0 exact38,078, ON42,701; host O0/O2 ASan+UBSan
OFF18/ON49 checks same callback checksum; current isolated
member exact independently validated42,727. Broader fresh
p3shared archive showed existing differences unrelated to
this source; actual optional native archive replaces only
066_r_device and retains all other95 exact prior native
members. No native timing or speed improvement yet.

New separate default-OFF `DUKEMP_XBOX_EARLY_PROCESS_MEASURE`
numeric first64 original frame markers only, before and after
original sys_frame, process cleanup, update/handler/system,
hw_frame and messages. Original registration priority/id
only; no clock, actor/map data, pointer, route or outcome
state changes. Exact root pinned target OFF/0 matches both
plain and existing frame timing source profiles; combined
ON21,458 and exact isolated original009 process22,045,
all62 other actual720 prism3d archive members exact. Root
detached exact-source host positive lifecycle O0/O2/ASan+UBSan
plain and combined, OFF1127/133 ON6137/801 for ordinary
80-frame/9-frame original quit paths, same callback sequence
and preserved timing calls. Bound64 freezes marker after
64 frames; no per-frame ongoing timing claim. Private matched
actual dual720 test linked; pending sole native guest.
A stable entered marker means last marked original source
call did not return during observation, not the cause.

Actual controller diagnostic completed original Right/Escape/
QUIT/Y and normal restart. Valid first-epoch controller
receipt seq742,185 original Adds and185 ordinary Removes,
all current owner groups zero,830,860 usable both additions/
removals; no pending closing members in that sample. Actual
destructor entry after this was not captured before expected
restart, so no separate dtor-entry claim. Runner exit0.

Actual matched dual720 early-process diagnostic 04:27 ET:
original source replayed exact ACK608/entity found609/
health-script610. Actual stable valid early receipt seq2964,
thread28, started14/completed13, active1, phase4 original
handler, edge1 entered, priority10/id0 (original server
registration), entered728/returned727. Last actual completed
display14/14, resolution1280×720 pitch5120, GL0, free1345
at that last present (not fault-time pages). Actual Granny
alloc failure0 and usable10,399,124. This reproduces the
previous source/present frontier while now positively locating
the incomplete original server handler, no evidence camera
or HUD or hardware frame entered afterward. Current bounded
observation still running; specific nested operation and
cause unproven. Source trace remains a numeric bounded
diagnostic only. Next investigate original active server
nested precache/init/destroy/physics boundaries without
changing gameplay or skipping work.

Additional matched real dual720 native diagnosis (04:34–36 ET):
three separate default-OFF original phase receipts, shared
numeric helper only. Exact pinned target and root host
qualification: server/exploder/spawner OFF/explicit0 matches
actual original configured raw object, ON only their new
receipt, existing memory query/GetCurrentThreadId and private
observer code. Original source callback boundaries, no
gameplay, outcome, names, IDs, addresses or content changes.
Root host O0/O2/Os each OFF106,908/ON119,669 checks, exact
original server body with same fixture callback counts
1168/803/1168/880,438 receives,219 physics; independent nested
positive scope3,542 samples/events, depth4. Helper also tested
the two actual original nested source bodies independently
(OFF2,907/ON7,336 each, same genuine synthetic call order).
Source edge published before separate valid memory API
completion; sample_event must equal events to be current.

Actual private matched 720 source-phase build preserves
previous dual720 early marker profile with only three original
module members replaced: prism3d019_server, duke_base079
actor_exploder and188 spawner_entity. Old isolated members
exact, all62 and315 others unchanged, respectively. Actual
two duke_base source members use prior exact O0 compile
profile, not an unrelated fresh CMake optimization difference.
Same original entry,198 constructors,89 imports,2MiB stack,
27-file disc with only test XBE swapped.

Native original E03 reaches exactly source608 ACK,609 entity
found,610 lhealth script, then stable early process marker
seq2964 and original server path **[1 handler,6 c_handler
pass,7 individual original c_handler]**, 195 entered/194
returned individual callbacks, valid thread28. Server
c_handler pass entry sampled real **496 available physical
pages** at valid event10, earlier than active event399.
Actual exploder receipt valid seq240/events60 and **all30
entry/return pairs completed**, ten original init calls;
spawner seq96/events24 and all12 entry/return pairs
completed, ten original init and one actual precache
spawn/kill both returned. Latest completed source-phase
memory API sample for each is **120 available pages**
(0.469MiB) at actual final initialization return, not stale
display f14. Server individual callback remains active;
no Granny allocation failure, no exact later operation or
fault cause yet. Strong evidence of severe live memory
pressure, not proof of an allocator abort or stalled precache
call. No gameplay or synchronization changes, no claimed 720p
player control. Further bounded source observation running.

### Original outer handler / early sound ownership, dual 720p

Acceptance target is true 1280x720, 16:9 (no stretch) and sustained
30 FPS minimum, with original visual and gameplay parity. 720p is a
required delivery profile, not a stretch goal; diagnostics alone do
not satisfy it. Keep the working 4:3 path independent.

Four additional diagnostics are opt-in and default OFF:
`DUKEMP_XBOX_EXPLODER_HANDLER_PHASE_MEASURE`,
`DUKEMP_XBOX_FIELDER_HANDLER_PHASE_MEASURE`,
`DUKEMP_XBOX_PLAYER_HANDLER_PHASE_MEASURE`,
`DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE`. The three first retain
the earlier distinct exploder/spawner receipts. Only selected original
method entries and returns are observed; no new game calls or state
changes. Shared fielder adds no memory query. The sound observer is
read-only: at the return of a genuine nonstream precache, while the
original sound owner is running, count strictly eligible source owners
with the existing source census. Monotonic lower pressure bands and
periodic samples are bounded by 2048 actual calls / at most 133 scans.
No retirement, waiting, or direct worker-voice state read.

Root reproduced exact pinned OFF/explicit0 objects, ON source targets
and independently compiled the extracted actual bodies. Outer-handler
host OFF135/ON3930 checks at O0/O2/Os, same original callback counts:
272 shared fielder, 192 exploder (48 init,29 damage,48 removal),128
player; ON2458 memory queries, OFF0. Sound precache O0/O2 ASan+UBSan
OFF2119/ON4200, 9 source loads/frees and 1 original MLRU touch in both,
no queue changes except cleanup, 2048 queries /133 scans on bounded
ON, frozen after limit. Existing sound retirement fixture assembly
still matches its prior exact digest. Actual CPU source build retains
314 exact other Duke archive members; only 079/092/116 and the single
DS8 sound object replaced. Same 198 constructor pointers, 89 imports,
2 MiB primary stack and 27-file private disc; only XBE changed.

Actual next 720p E03 run again reaches source608/609/610 and stops
after 120 seconds without source or present progress; runner clean
exit. This time outer exploder is active path [1,4] (original contents
spawner init), prior nested exploder active [1,3], spawner [1,2]
(actual original spawn script); stable current edge samples 230 free
physical pages. Shared fielder completed all50 observed pairs, player
outer receipt not entered. Earlier separate native run completed these
nested calls at 120 free pages, so do not assert a unique failure
operation across both histories. Granny failure0 and live10,399,124
usable, 14 completed presents; no player control or 30FPS.

Actual early sound receipt valid sequence44, calls593/samples22,
thread28, 478 free pages, band1: 188 encoded owners 5,945,079 bytes,
92 source-unreferenced 2,108,500 bytes, but only **9 strict eligible
owners / 281,343 logical bytes**, 83 excluded /1,827,157 bytes, 96
referenced /3,836,579 bytes. Earlier call128 at3220 free pages all
56 encoded 2,717,660 bytes were worker no-voice, yet **zero** strict
source eligible; even 16 source-unref owners were excluded. Captured
low-band strict eligibility is below a useful half-MiB target and is
not proof of physical pages returned or per-owner worker-voice zero.
No earlier retirement policy is activated from this evidence.

A separate matched 1536 KiB primary-stack diagnostic (existing source
guard plus actual PE/XBE stack reservation, not a change to 2 MiB
default) has the same 32446 map identities, 198 constructors and
89 imports. Actual kernel stack extent 1572864 bytes, entry available
14255 pages. Original source progressed to 611 avatar spawned,
614 camera script read, then 615 original DS8 sound admission error.
Server completed 227/227 calls; nested exploder30/30, spawner12/12,
outer player9/9; latest genuine source server physics return sampled
**7 free physical pages**, player last sample167. All 14 previous
presents completed, attempt15 is status6 in-flight, not a completed
controllable scene. Sound census now at callback599/295 free pages
finds 18 strict source eligible owners /556,390 logical bytes, not
physical reclaim or per-owner worker quiescence. Music loading
failed; audio parity and reliable 720p/30FPS are not established.
Existing source staging uses engine memory-manager allocation and
the public audio admission copies into separately owned storage;
no directly compatible ownership transfer proven. Keep ordinary audio
and current strict source/worker lifetime unchanged.

Separately qualified default-off
`DUKEMP_XBOX_GRANNY_TEXTURE_PIXELS_MEASURE`: real original
texture constructors, ordinary Unload and destructor observe only
the owned original byte-array base requested/usable size and matching
numeric lifetime. Existing source teardown unchanged, no image
contents read, no forced unload or eligibility claim. Pinned raw
OFF/0 1288 bytes exact, ON3331; host O0/O2/Os OFF17129/ON124649
checks, 1536 synthetic constructed objects, 308 defaults, 1408
ordinary unloads including repeated empty returns, 1052 actual
allocated arrays all freed (525 unload/527 destructor), ON2104
actual own-base size queries. Actual retained Granny archive only
045_texture changed, other85 members exactly retained. Linked
native numeric census ready; no measured saving yet.

Original PC default DX8 source genuinely supported 32-bit RGB with
D16, stencil disabled; Xbox port currently D24S8. A separate
original DX8-compatible 32-color/D16 candidate is being independently
qualified, with native format/tile/clear/normalization/close and
original no-stencil use required. Arithmetic gives 448 physical
pages (~1.75 MiB) possible saving at 1280x720, not yet a measured
native saving. Do not expose or promote without actual GPU depth
readback tests, full mode lifetime, and original gameplay parity.

### Native original DX8-compatible 720p depth profile

The original PC DX8 normal X8R8G8B8/R8G8B8 32-bit color modes
select D3DFMT_D16 in init/reset, stencil disabled; PC OpenGL uses
a different depth choice. The optional Xbox profile
`DUKEMP_XBOX_DX8_D16_DEPTH=ON` requires Xbox core dual-color and
`DUKEMP_XBOX_DUAL_COLOR_720P=1` with the qualified wrapped
128/256 KiB profile. All unsupported/default configurations remain
unchanged. Genuine 32-bit color and 1280x720 are retained.
Only the exact 720p profile switches 24/8 to 16/0; legacy 640x480
continues 24/8. Original depth precision differs by format: do not
claim bit-identical depth between D24 and D16 at nearby values.

Reproduce synthetic numeric geometry with
`port/tests/xbox_d16_depth/build.sh NXDK PBGL LLVM_BIN NEW_OUT`
using the pinned public SDKs, and independent host arithmetic
`port/tests/xbox_d16_depth/host.sh CLANG`. Source generator preserves
the original owner and default OFF; all seven actual pinned
OFF/explicit0 objects normalize exactly to the old objects. Native
game candidate replaces only original GL 001 member (other two exact),
PBKit/PBGL core, explicit stock state/info/misc owners, and display
admission; original source unaffected outside port overlays. The
source owner verifier checks 49 PBKit,10 PBGL core,32 state,5 info,
4 misc exact definitions, one owner each; stock state/info/misc
not selected. Current CMake generated GL source exact SHA
7f98b1e5ce2af13c6e3b58bda21510acc20800ec92d512c1dffa96f5ff328ef7.
Root standalone reproducible build linked all three fixture arms.
Pinned host O0/O2 ASan+UBSan **196,620 checks** each.

**Actual native A/B:** OFF seq2/status1/checks525, ON seq2/status1/
checks543, six ordinary close/reopen cycles each (640,720,720,
640,720,640), 72 genuine completed presents each, 648 original RGB
+66 prior-front +156 depth-probe RGB =870 actual comparisons each.
All60 depth and18 precision-specific quantization probes pass per arm,
ON18 intentional unsupported stencil API rejections, actual query
16/0 only at 720. Genuine GPU tests preserve expected far/near/equal,
clear, write mask, range and per-format near-quantization colors.
All close DMA/vblank complete, exact original 640 depth1228800 restored
after actual D16. Warm same-mode OFF before/closed15259/open12489 costs
2770 physical pages; ON before/closed15258/open12936 costs2322:
**exact 448 real 4096-byte pages (1.75 MiB)** reduction, with depth
allocation3686400→1851392 (logical1843200, aligned16KiB). Native
negative close test PASS8, pending phase2, free12937→12937, retains
actual 7372800 color/1851392 depth/270336 push and texture/context,
no unsafe retirement or reopened mode. All three runners exit0.
Synthetic timing varies between runs including unchanged 640; no
causal FPS claim.

First separate normal matched E03 D16+1536KiB stack diagnostic reaches
source611 avatar,614 camera,621 original HUD script,625 original
stats world script and **626/627 loaded/allocated**. Actual 16/16
completed 1280x720 presents at161 free pages vs previous D24 run7
(different source memory; not another isolated 448-page comparison).
Music source admission still fails, ambient admission errors from
the prior run were not logged in this run. The original stats world
is intentionally preloaded active, participates in save/restore and
must not be deferred or removed without source parity. Subsequently
unexpected guest new entry; no normal Quit. Last stable actual
resource status2, attempt125/124 completed, original compressed mip1
128x128 RGBA, input65536/scratch16 bytes, 46 free pages at conversion
description. Existing DXT mip writes to preallocated chain; no new
backing allocation asserted at mip1, no returned GL error or exact
abort receipt. Reboot cause remains unproven. Root stopped the runner,
no playable 720p or sustained30; true widescreen geometry separately
qualified source but not active in this isolated memory trial.

### Original definition-child and dstring ownership: measured no-go

Default-off `DUKEMP_XBOX_DEF_CHILD_POOL_MEASURE` records only the
genuine separately allocated 224-byte original child-pool shell
constructor/ordinary clear-delete lifetime and numeric original getter
occupancy. In combination with existing default-off dstring ownership
census, no allocation, access, parse, capacity, or release policy is
changed. Occupancy/get counts are cumulative, not evidence of a pool
being unused/empty now. Original data and pointers remain private.

Pinned exact normalized OFF/0 def_obj33951 → ON37445, dstring1791 →
ON5124. Actual retained p3shared only members018/021 replaced, other94
byte-identical, previous198 constructor relocations and89 imports
unchanged. Exact CMake generated source and O0/O2/Os extracted host
fixture PASS86919 each,2048 original synthetic child constructors/
destructors,4864 genuine getter calls,4096 allocations/frees balanced.
Prior dstring host198859 checks each optimization. Linked ordinary
480 E03 diagnostic map32429→32439.

Real native 480 original avatar/camera/HUD/stat world and actual
submitted rendered level reached. At initial settled scene around
frame39+, valid def child sequence1788/events894:461 created,
24 retired,437 live, **103,132 actual usable bytes**, 236 each.
Dstring sequence27922/events13961:9649 allocated−3890 freed=5759
live, requested234956, usable303956, exact logical minimum125882,
**109,074 logical capacity slack** and allocator rounding69,000.
Even impossible full removal of both live owner groups totals
407,088 usable bytes, below 0.5MiB. Getter emptiness and historical
retirement are not current unused owners. No new shrink or release
policy justified.
Actual paired HID Right changed visible scene, real F5 save both
existing worlds and real F9/Y restored original map and stats with ACK762
and later completed presents. At first restore sample def live371/
87556 usable, alloc139948−free52392. Dstring live5234/278296 usable,
requested215596/minimum115976, slack99620. No growing cohort shown
by this sample; different histories, not proof for every campaign
or terminal teardown. Original ESC then began ordinary menu load;
report terminal separately, do not infer clean close.

### 720p preparation and audio

Actual D16+1280KiB stack separate diagnostic earlier: exact kernel
1310720, entry14319 versus1536 entry14255, +64 actual pages. Mode
cost2922 unchanged; frame14 free1984 vs prior1920, +64, same actual
CRT20400728/20578304 at sampled f14. Source611 avatar/614 camera,
615/616 ambient admission errors, 16 completed real 720p presents
at37 free pages vs previous D16/1536 161 (mixed histories), then
unexpected new original entry before HUD/stat world; runner stopped
automatically. Last real DXT receipt24/24, resource28/28, GL0; no new
in-flight upload in this run. No confirmed fault cause or evidence
the smaller stack solves it. Keep 2MiB default, 1536 previously reached
furthest original startup. Do not reduce stack further on speculation.

User approves original D16 depth for this 720p case; 32-bit color
retained. Combined D16+true-widescreen source qualification passes
all11 core TUs and independent window owner; unchanged target OFF/0,
ON exact combined GL and prior wide10 raw objects, original constructor
relocations retained. Source composition host8 arms,1216 total numeric
checks; actual native full game still required. Staged independently
linked normal original entry without map override, same private 720
profile, original Hor+ world and authored UI. Not a completed
playability, parity or 30FPS verdict.

User queried XBADPCM/MP3/OGG. Actual pinned NXDK exposes fixed PCM AC97
XAudioInit/Play/Pause/ProvideSamples and native SDL 48kHz S16 stereo,
not compressed APU voice ownership. Original Xbox APU can decode
ADPCM hardware blocks, but this port would need a separate full
native voice backend, preserving existing gain/pan/rate/seek/loop and
ordinary worker lifetime. At current 720 frontier gross hypothetical
decoded-effects savings ~0.8–1.0MiB before hardware metadata/quality
and not known eligible. Existing compressed OGG source cache remains;
ADPCM may increase its size. Preserve original OGG; no media
conversion, decoder changes, or new retention policy. Actual strict
encoded eligibility previously ~0.67–0.86MiB logical only, same
existing acknowledged source pressure path active; no assumed
physical recovery.

Ordinary 480 followup: actual source763 Escape, generated menu thumbnail
and genuine menu, selected Quit via real HID, source771 quit,
774 disconnect and775/776 saved both original worlds, expected new
entry; runner stopped clean. Last pre-restart display close status5,
836/836 presents; actual controller371 adds/371 removes, live0.
Last def-child sample before teardown still371 shells (87,556 usable),
last dstring sample4904 live requested188,976/usable247,776/minimum98,149,
not terminal zero. Neither observation is a monotonic growing cohort or
a teardown leak proof; no inferred free. Existing GPU texture census
stat5 zero live, last Granny sample nonterminal. No reason to prolong
small-owner measurement.

Combined D16+truewide linked normal entry (not direct map) preserves
32454 map identities and original198 constructors/89 imports; the
new source composition member scopes independently retain all other
archive members and exact legacy behavior. Root independently compiles
combined GL with existing D16, OFF/0 raw41720 and ON42187, isolated
ON42650; same previously qualified remaining wide owners and window.
A separate qualified optional `DUKEMP_XBOX_MEMORY_CENSUS_LOW512=1`
requires existing `DUKEMP_XBOX_MEMORY_CENSUS=1`. It adds one bounded
attempt on first genuinely completed present at <=512 actual free
physical pages; original ordinary cadence markers never moved by
the extra sample, no retry if trailing query fails, forced mode open
and close do not consume it. No allocation/trim or policy changes,
unchanged receipt ABI and imports. Exact source host O0/O2 ASan/UBSan
OFF148/ON153 checks; actual pinned D24 and D16 OFF/explicit0 match
previous exact objects, D16 ON13595 adds one private Boolean.
Reproduce `port/tests/xbox_memory_census_low512/run.py`. Root normal
source linked with the independent low512 owner only, map32454→32455,
original 198 constructor identities/89 imports and mapped image size
unchanged. Guest qualification of this ordinary boot remains separate.
The observer is not a new allocation-policy or a claimed FPS fix.

Actual normal boot D16+truewide+low512 with no map override: genuine
intro and original attract demo001, original E03P01_A02 source
avatar/camera, original centered menu at actual 1280x720x32
(pitch5120). Internal completed frame178 confirms authored centered
menu rather than simply expanding it to full width; no user
screenshot or claim of actual in-level truewide yet. Earlier main
menu focus observed Load Game, but first run unexpectedly returns
to a new source entry before actual New Game input acceptance.
Only 190 completed native presents, no player control/campaign/FPS.

Actual low512 receipt valid sample f185, physical available33→33,
CRT arena20,709,272 + mmapped5,656,680 =
**26,365,952** footprint =24,729,208 used +1,636,744 free,
top235,328. f190 physical17→17, footprint26,169,344,
used24,634,168/free1,535,176/top38,720. From named near-time f161
physical1972 to f185 consumed1939p /7,942,144 bytes;
CRT footprint grew6,115,328, of which mmapped grew5,656,576.
Distinct actual source GPU contiguous texture receipts near f160
and184 grew389120→2166784 (+1,777,664); together growth7,892,992,
only49,152 below actual physical change (non-atomic snapshots).
Then CRT footprint −196608 while GPU backing +262144 reproduces
the later observed −16 pages. Within CRT, worker audio total
encoded+decoded+rings grew4,691,781→7,493,312 logical and Granny
live usable7,329,768→7,521,236. Do not count these again on top of
CRT, or infer a specific leak. Actual normal attract scene reset
cause unproven, no accepted player control. A second normal test
will use actual original menu focus and genuine keys, not force
game state.

The numeric offline performance assessor
`port/tests/xbox_display_performance/display_perf.py` has12 passing
synthetic scope checks. Run with explicit verified real-control
interval only (no intro/menu/demo/load/reset) using actual display
receipt JSONL, mode width/height and host start/stop seconds.
Requires >=60 measured seconds, stable receipt and mode, positive
even sequence, display status3 genuine completed submissions at
both ends; status6 in-flight contributes no new frame. Requires
sample gaps <=3.5 seconds and checks overall plus every sampled
>=10 second interval reaching the threshold. Report observed
completed submits/host second only; physical Xbox hardware and
entire campaign need separate proof. A synthetic PASS does not
establish game30.

### Follow-up: map loader scratch is not dynamic CRT pressure

The actual E04P02_A02 post-rescue restore low-water sample was
64 available physical pages (63.750 MiB occupied), CRT footprint
31,072,256 B with 30,987,864 used and only 84,392 internal free.
The original source signals retiring world ownership before
synchronous replacement allocation; actual old-server scheduled
teardown occurs later. The exact measured owner attribution is
still missing. Prior source-specific raw-loader measurements
cannot be subtracted from that CRT number.

Source `mm_alloc_mem` delegates to the original
`core->mm.alloc_mem(size,0)`; every raw map loader temporary
(mesh, visible tree, box, lightmap), and final item storage,
belongs to the existing fixed source payload pool. Those buffer
sizes are requested in-pool overlap, not additional committed CRT
pages. All48 previously measured raw scratch scopes released
their input through the original owner. A01 mesh raw462,014 and
typed778,304 B, intro lightmap raw887,254 and typed1,191,648 B
were exact prior distinct-map cases; not current E04 sizes.
The original gdata/mbio paths use in-memory pointer/size passes
and the enabled ZIP read path already decodes directly into
caller storage. No drop-in streaming implementation established
with identical parser/file/owner semantics. Eliminating these
raw requests under the unchanged fixed-pool contract has
zero demonstrated external physical-page benefit. No source
pool change or speculative early free is justified. Continue
matched existing whole-heap/caches samples through ordinary
restores rather than treating requested sizes as live physical
reclamation.

### Ordinary 720p repeated named checkpoint restore, HAL R3

Exact prior qualified HAL R3 XBE
77fc932530935f1939404511fcc55ca93456fd8e912996a4c79530624feb115e,
ISO fb2b780da68b6c7bfc4eadef812d29a3fdc43d3814a50e87f4e022918250293f.
Copied original named lower-ledged A01 master
914d9066b1144c7cb14d01d6db5ed426fbcd802f52beff7a82caa1e42283ec86
and exact ordinary HDTV EEPROM. Actual original 1280×720
mode, HAL free6226→7126 +900, borrow1. Original Load Game/
My Game/Play ACK745, f481 lower AC ledge HP52/pistol107/Nuke1.
Ordinary F5 source746–751 genuine map/sky save, actual original
64-row thumbnail callback and f518 PROGRESS SAVED. No movement
or other saves during comparison; no review-held intervals.

Existing validated physical/CRT aggregate snapshots (not
atomic between different owners). All entries here have
matching before/after heap footprint, exact sum checks, valid
heap flag and available-page endpoints matching.

| Completed frame | Phase | Free pages | CRT footprint B | CRT used B | Internal free B |
|---:|---|---:|---:|---:|---:|
| 598 | pre-restore neutral | 1835 | 21,946,368 | 18,971,704 | 2,974,664 |
| 718 | pre-restore neutral | 1577 | 22,999,040 | 20,138,808 | 2,860,232 |
| 838 | first post-ACK neutral | 1313 | 24,084,480 | 20,735,528 | 3,348,952 |
| 926 | first post-ACK pressure | 616 | 26,935,296 | 24,961,448 | 1,973,848 |
| 1046 | first post-ACK neutral | 649 | 26,935,296 | 24,961,240 | 1,974,056 |
| 1166 | first post-ACK neutral | 649 | 26,935,296 | 24,961,384 | 1,973,912 |
| 1286 | first post-ACK neutral | 649 | 26,935,296 | 24,961,384 | 1,973,912 |
| 1329 | second prompt | 487 | 26,935,296 | 25,075,928 | 1,859,368 |

Actual first F9 source752, f772 genuine confirmation, second
F9 source757/758 named Load My Game q. Original restored map
847–848, existing avatar872/camera873/HUD881, sky886, ACK888;
f799 transitional black, f804 same actual ledge/HP52/107/Nuke1.
First F9 observed completed loading min1265p f773 (29 samples
including f804), whereas the post-ACK neutral interval reached
616p at f926. Before prompt min1138p. Matched settled
f718→f1046 CRT +3,936,256 B (arena +1,835,008 B /448p,
mapped +2,101,248 B /513p); used +4,822,432 and internal
free −886,176. Cache samples around f718 14 slabs/3584 slots/
3063 used, actual GPU backing2,371,584 B; after f800
24/6144/2951, near f928 24/6144/2952, GPU2,236,416 (−33p),
strict eligible0. The +10 known metadata slabs are retained
high-water, not all CRT growth. Existing independent audio
logical receipt pre f718 kept1,704,442 B (eligible1,433,586,
referenced270,856), encoded3,388,465/ring196,608; post
f926 onward kept3,801,082 B all referenced/eligible0,
encoded and ring unchanged, 20 actual current voices
(18 shared/2 ring). The +2,096,640 B decoded logical increase
is near the mapped-owner difference, but receipts are not
atomic and allocation identity/page causality is unproved.
No safe audio reclamation or policy change.

Actual f1305 still exact same pose/HUD. Second real F9
prompt source889–890 f1331 and confirmed, ordinary source
continued through same-map sky restore1022. Last completed
old display f1374 free471p (62.160 MiB occupied, 34 observed
completed samples in second prompt/restore, GL0). No
second connection ACK or actual restored gameplay arrived.
Instead a distinct genuine entry stage1/7 followed, receipt
sequences reset, fresh 1280×720 mode and HAL6231→7131 +900.
No original Quit or HAL close receipt. **Second ordinary
restore failed by actual unexpected new entry.** Last valid
whole was f1329, 487p free, not fault-time measurement; no
specific allocation failure, owner, emulator fault or other
cause demonstrated. Host then deliberately stopped new
entry. No third restore or misleading success. This confirms
serious runtime/reload memory pressure and the incomplete
720p lifecycle, not a proven leak, physical FPS or ordered
campaign acceptance. Next compare same ordinary checkpoint
and mode-specific ledge with preserved known profiles and
normal 640p mode, while keeping original data and source
lifetimes unchanged.

Independent second-restore audit: f1329 whole487 is the
**first confirmation prompt before the second F9 make**.
Prior f1286/f1305 stable649, unchanged CRT footprint/arena/
mapped/VM at f1329, used +114,544/internal −114,544.
Adjacent cache f1331 shows GPU2,899,968 B versus
2,236,416 (+663,552 B =162 pages, exactly the free-page
drop); slabs24 unchanged/used2960, no cold items. Last
old audio receipt after prompt valid logical referenced
3,805,324 B (+4,242), encoded3,400,786 (+12,321), ring
196,608 unchanged, eligibility0. This correlates prompt
texture ownership numerically; not a fault-time allocation
attribution. Actual second confirmation source893–894,
disconnect902/save903/restore910, A01 restored983/allocated984,
existing avatar1008/1009, camera1012/HUD1017, sky1022.
Late cache f1369/1373 12 live/274,432 B GPU versus earlier
101/2,162,688 B at f1367, original source allocations still
changing, 24 metadata slabs. The final f1374 display remained
471 free; late whole/worker samples did not arrive, so no
valid terminal CRT or audio delta. Existing stderr did not
identify an aligned failure/allocator/GL reason. Explicit
source normal sound deletion is queued through the actual
worker, and shared/stream owners differ; aggregate referenced
decoded growth does not establish duplicate sound identity
or a missing ordinary release. No safe current decoded
release, no held path or conjectural disposal.

### Matched ordinary 640p comparison, same named ledge and HAL R3

Same exact XBE/ISO and original named saved-ledged master as
720 repeat trial. No configuration file edit: actual original
Graphics menu selected640 at f587, accepted f692, original
shutdown/init616–617, HAL720 close then640 +300p. Actual normal
menu Quit626–633, valid close/adoption, new actual640 epoch.
A host-stopped copy of that resulting ordinary preference disk
was used for a clean cold 640 comparison (new collector epoch).
No gameplay state or data modification. Cold actual free
8212→8512 +300p; prior7206226→7126 +900p. Difference1386p,
mode/transfer net1384p plus two initial kernel pages. Same
CRT3,670,016/image1315/stack515. Actual ordinary saved
Play ACK745/f394 same lower ledge/HP52/pistol107/Nuke1;
genuine F5 source746–751 map/sky and original thumbnail64
rows, f404 PROGRESS SAVED. No later movement/save until Quit.

| Completed frame | Phase | Free pages | CRT footprint B | CRT used B | Internal free B |
|---:|---|---:|---:|---:|---:|
| 480 | pre-neutral | 2515 | 25,059,328 | 22,791,496 | 2,267,832 |
| 600 | pre-neutral | 2515 | 25,059,328 | 24,144,216 | 915,112 |
| 700 | first loading | 1948 | 29,253,632 | 29,191,688 | 61,944 |
| 820 | first post-neutral | 1443 | 29,450,240 | 29,391,336 | 58,904 |
| 940 | first post-neutral | 1363 | 29,777,920 | 29,726,152 | 51,768 |
| 1035 | second loading | 699 | 34,365,440 | 34,356,056 | 9,384 |
| 1041 | second loading | 244 | 34,365,440 | 32,679,272 | 1,686,168 |
| 1155 | second post-ACK | 1539 | 29,229,056 | 22,526,024 | 6,703,032 |
| 1222 | second post-neutral | 842 | 32,079,872 | 26,813,640 | 5,266,232 |
| 1342 | second post-neutral | 874 | 32,079,872 | 26,813,752 | 5,266,120 |

All these are valid existing whole/heap snapshots (exact sums
and footprint/available endpoint agreement). Actual two-step
F9 f663 and restored ACK888/f715 same visible HUD/ledge.
Settled f961 same pose. Second prompt f1002, genuine
confirmation893, restored same map and sky1022, source1023
connection request, **source1024 actual port sound admission
error for city_loop.ogg**, then ACK1025 and actual f1072,
f1456 same ledge/HP52/107/Nuke1. This is two completed gameplay
restores, not full audio parity. The exact current source
sound loader prints this message after a successful file read
when port_sound_new returns null; it frees its original
temporary buffer. Neither missing file, exact allocation
failure nor root cause proved. No music extraction or change.

Pre-F9 audio logical kept3,407,610→3,801,082 all referenced,
encoded3,388,465/ring196,608, independently timed. This is
residency growth even without F9, not exclusively reload.
Pre f600→f940 CRT +4,718,592 B (1,152 pages, all arena; mapped
5,136,520 unchanged), used +5,581,936 B, internal −863,344.
Cache14→24 slabs, nearby GPU2,150,400→2,146,304, no
material proven reclaimable owner. Audio near f940 logical
kept5,389,184 all referenced/encoded3,422,718/ring262,144.
Second f1035→1041 cache GPU274,432→2,052,096 (+434 pages),
sampled cache free699→265; whole f1041 free244 separately.
Second loading audio near f1041 kept1,588,102/encoded602,653/
ring65,536, only5 voices; ordinary real retirement occurred.
Post2 f1155 mapped fell5,136,520→136, later f1222
mapped2,850,952 and audio kept5,389,184 all referenced,
encoded1,117,073/ring65,536; no eligible decoded reclaim.
f940→f1342 footprint +2,301,952, live used −2,912,400,
internal free +5,214,352, arena+4,587,520/mapped−2,285,568.
No additional metadata slabs beyond24. These independent
non-atomic observations establish significant residency and
high-water capacity with actual frees, not monotonically
growing live bytes or a unique cause. At 640 the severe
sample244p = 63.047 MiB occupied; lowest completed old
frame265p, actual physical low not fault-time worst bound.

After second neutral stable phase, genuine Escape
source1026–1031, original thumbnail callback1029,
actual Quit prompt f1596, confirmed Y/source1034.
Original world disconnect1037, map/sky saves1038–1039,
module unload through1044. Terminal display actual status5
f1632 completed=attempted, GL0, free1669, dimensions/pointers
zero. HAL stable seq4/status3 borrow0 close1 adopted
2,457,600 B and free1669; whole valid CRT32,079,872
used24,238,008/internal7,841,864. **No fresh actual entry
or later unload receipt** for approximately one minute
after close; last audio and whole receipt remain stale
as of prior close, not final owner proof. Deliberate host
stop after bounded wait. No normal full restart success
on this repeated-restore epoch, no third F9 due low
headroom and audio error. Original order, settings beyond
mode, audio and game data retained. The 50 MiB target
and complete lifecycle/audio parity remain unmet.

## Static-storage bound (2027-01-02, independent linked-map review)

Ordinary stock480 .bss 670,884B, HD-thumbnail 670,900B,
HD HAL R3 670,916B, merged into PE .data virtual
1,091,088 / 1,091,104 / 1,091,216 vs raw420,352
(zero tails670,736 /670,752 /670,864). Entire theoretical
BSS approximately164 pages plus alignment; these are
linked extents, not measured owner-specific physical
residency. Three exported original RGB lookup arrays
(rgb_{add,sub,mul}_table, src/p3shared/rgb.cpp:11–22,
src/include/p3/p3_image.h:111–119) exactly65,536B each
preserve original public array ABI and live map_patch
consumers. Even the impossible removal of *every other*
BSS byte leaves at most474,308B, below0.5MiB. Other map
span upper bounds: binds43,008 (original MAX_BINDS256
and returned pointers); light set32,784; qualified Granny
knot-share scratch32,768+24,576; impulses21,420; original
material table18,432 (256×72); send/receive16,384 each,
input events13,316, command buffer12,800. None qualifies
as a large measured safely disposable owner. Earlier
large scratch changes are already linked. Existing actual
whole image pages1314 stock/1315 HAL R3 do not isolate
physical BSS savings. Avoid original capacity cuts or
further low-yield static size trials; no new policy.

## Isolated ordinary profiling arm: three optional observers OFF

User reported ~18 FPS from the private normal-entry XISO
in local Xemu; mode, scene and counter identity not yet
confirmed. At 18 distinct completed frames/s, 55.56 ms
would need 40% less frame time to reach 30 FPS. Cloud
host/KPC and real console frames are not interchangeable.

The delivered ordinary combined 720 HAL R3 + guarded SDL
size build has independent optional pure source observations
FRAME_PHASE_MEASURE, FRAME_TIMER_MEASURE, MEMORY_CENSUS
(with LOW512). Other cache/texture/HAL/display/input/audio
owners and contracts are not optional profiling changes in
this trial. Replayed exact ordinary phase TU (original final
O0 and all other options), OFF raw norm
015dabe25e4ceadfd21b61f683f8a0f57709200f3f0952686a56ea49872a0c07.
Exact process archive isolation, sole copied receipt-name
mapping removed, 62 other ordered prism3d members unchanged.
Frame timer system OFF norm
adc92481dd6cde5518f7e99dfc2a5674a5796a5ea590a486d644cf7931ff7afb.
Actual existing HAL transfer display ON byte-exact normalized
replay; optional whole-census OFF norm
5a9ff59861eff70a9f8155c554ae71cb56440be84d110dcd8a547f58728278d5.
All three current owners retain same real behavior; external
diff only those receipts and now-unused QPC/thread/mallinfo
calls, no new external definitions. Exact delivered baseline
PE timestamp-only and all prior map identities, new link
diff removes precisely three pure observer receipts and 27
private observer helper/variable identities. No additions,
89 imports and 29 original ctor segments/198 pointers
unchanged, same 2MiB original stack; mapped image5,156,864
→5,152,768B (one page theoretical). Other link input files
unchanged, original HAL transfer and normal display receipt
remain present. No source/capacity/lifecycle/held lane changes.

Private candidate XBE
21144eeab943fee448031029cc74de39b69f89df6d2c812c2773a7c6aae19bae,
ISO f03385337c17c30aee8d5ff2deb5ec9b30b1f3688179a888f5e0988e80cb5ebb,
all26 original data files equal, sole XBE changed.
Separate ON/OFF ordinary same copied master and HDTV
profile prepared, not native-qualified. For timing compare
both with the same existing basic normal-entry/display-only
runner rather than requiring absent optional diagnostics;
no change to acceptance or receipt criteria, no campaign
claim. This separates observable profiling overhead only;
no promise of substantial frame-rate gain or new production
default. Source original behavior remains unchanged.

### Observer-ON ordinary reference, strict timing HOLD

With identical basic normal display/source runner, exact
delivered observer-ON image and original named master:
normal Play ACK745, actual f386 and f512 same lower AC/
billboard ledge HP52/pistol107/Nuke1, true1280×720 GL0.
Predeclared neutral f394 t222.552 onward, stable506/1
image/subimage. First scope f394→500 106/77.514 host
sec (descriptive731.26ms), but strict existing coverage
oracle HOLD due f459 t255.820→460 t260.171 gap4.351s.
After genuine f512 endpoint capture, independent second
neutral start f513 t310.587: gaps f529 t329.995→530
t335.349 (5.354s), then f530→531 t339.858 (4.509s).
Second scope invalid before60s, no third cherry-picked
interval, no altered coverage criteria. Deliberate host
stop. Stable scene and actual rendered output positive,
observer performance not established. Separate exact
observer-OFF ordinary run may establish functionality,
not causal speed comparison without a valid matched scope.

### Observer-OFF actual ordinary menu / gameplay / save / restore / restart

Exact private three-pure-observers OFF candidate from same
unmodified copied master/HDTV profile, same existing basic
runner. Original stage7 retained14191p vs ON14190; actual
720p pitch5120 GL0, entry mode9208→6286 (same −2922 pages).
Ordinary menu f115; named Load Game thumbnail f402 after
initial incomplete render, original Play/ACK745, f771 and
f842 same lower ledge/HUD52/107/Nuke1. Predeclared stable
f772 t177.952→841 t243.258 69/65.306s descriptive946.46ms,
17067 draws/12765 indexed, image506/sub1 constant GL0.
Strict existing timing oracle HOLD (f840 t237.633→f841
t243.258 gap5.625s). Both exact observer arms held; no
causal overhead, speedup or regression conclusion.

Actual Left f858 same wall/genuine movement, F5 f878
PROGRESS SAVED and source746–751 original thumbnail64
rows/callback. F9 f893 valid modal, second genuine F9
original named quickload, restored A01/sky and actual
ACK888. f943 same saved graffiti wall/HUD52/107/1.
Actual fresh Right f956 changes position, same HUD;
Escape f968 original menu/thumbnail source889–894.
Ordinary Quit f993 real dialog, Y source897, disconnect900,
world/sky saves901–902; native terminal f1023/status5 zero
dimensions/pointers GL0, free2975 pages. Actual subsequent
new entry stages1/7, fresh 1280×720 f1 GL0/free7189.
Deliberate host stop after fresh entry, no second restore.
Thus current pure-observer OFF normal-entry and single
restore/ordinary restart tested positively, no HAL/CRT
numerical claim (basic runner doesn't poll those).
No default activation or distribution, neither timing
arm supports a performance conclusion.
