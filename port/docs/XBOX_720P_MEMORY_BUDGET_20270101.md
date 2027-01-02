# Stock 720p physical memory budget (January 1, 2027)

Two genuine normal-entry stock-console diagnostics independently reached
first-level avatar, camera, HUD and sky initialization, then restarted
before a verified controllable frame. The latest loader observer did
not change source allocations or releases. Its last completed display
was 1571/1571, 135 free physical pages; earlier direct-cold R3 was
819/819, 122 free. These are 64 MiB guest totals, not title-only charges.

The original user target is about 50 MiB occupied if interpreted as total
physical system RAM, corresponding to 3584 free pages on stock 64 MiB.
Latest observed 63.47 MiB occupied at the last completed display leaves a
13.47 MiB gap to that ideal. R3 63.52 MiB independently matches that
frontier. This is not a measured crash-time fault count or a statement
that 50 MiB title-only is unattainable.

## Owner-based accounting

Compare valid last pre-reset numeric census f1570 vs R3 f818. The fixed
mode allocation and other size receipts are separate owner observations;
they are not guaranteed to be simultaneous. Do not sum logical request
traffic, mallinfo and VM commitment as independent allocations.

| Distinct approximate source owner | Latest | Prior R3 |
|---|---:|---:|
| Fixed HAL/display/depth/push owner | 3222 p / 12.586 MiB | same |
| Named actual GPU cache owner | 687 p / 2.684 MiB | 688 p / 2.688 MiB |
| Public CRT arena plus mapped footprint | 5956 p / 23.266 MiB | 5972 p / 23.328 MiB |
| Nominal fixed source pool, independent of CRT | 4096 p / 16 MiB | same |
| Subtotal (approximate owner scopes) | 13961 p / 54.535 MiB | 13978 p / 54.602 MiB |
| Observed occupied at respective census | 16050 p / 62.695 MiB | 16063 p / 62.746 MiB |
| Unattributed difference (not an established leak) | 2089 p / 8.160 MiB | 2085 p / 8.145 MiB |

Actual qualified fixed mode accounting: HAL900 pages (retains real
SDK debug/close framebuffer), two 32-bit color surfaces1800, D16 depth452,
push66; four residual pages not individually assigned. Changing menu
640→720 adds 1984 display pages and31 named texture pages, no unexplained
old-mode retention. Source pool request16,777,216 bytes via original
VirtualAlloc; actual startup interval decreases4100 physical pages, with
the extra four not individually assigned. Previous valid pool sample
15,919,352 used/848,764 free/largest786,360; later invalid snapshots are
not fresh pool measurements. Do not reduce the original fixed pool.

Latest census CRT used20,305,720, free4,090,056, top34,448; previous R3
used19,870,808, free4,590,504, top62,912. Most free extent is interior
retained allocator capacity, not readily returnable physical pages. It
is not a source leak or entitlement to trim. Kernel VM committed totals
include CRT/pool, so are **not** added. Image1323/1322 and aggregate
kernel stack483 each, kernel cache16, kernel pool8/5 pages are separately
reported cross-checks only; treating those as distinct would leave about
259 pages on each run, but categories are non-atomic and not proven
fully disjoint. Primary measured stack384 pages is already inside kernel
stack aggregate; do not add it again. Current audio stack-specific
receipt was not sampled, so no separate current audio stack claim.

New named loader measurement confirms 48 real input allocations and
all 48 releases, zero input scratch at restart, max one active input,
2,078,902 peak requested raw + new typed result (intro lightmap). This
logical request pair/cumulative traffic is **not** added to RAM budget;
final typed lifetime retained original source behavior. No safe large
unaccounted allocation identified by this scope.

## Separate possible color format, not an approved or active change

The user approved D16 **depth**; current actual 32-bit color remains.
Original PC DX8 had enumerated genuine R5G6B5/X1R5G5B5 modes. Pinned SDK
HAL and stock PBKit source contain 16-bit color mode support; this is not
actual 720p RGB565 qualification for the port's dual/D16 renderer.
Counterfactual 1280×720 RGB565 dual color + HAL would reduce 32-bit
surface storage by 1350 pages (5.273 MiB), all other sizes unchanged.
Existing PBGL reads 4-byte BGRA, clear/state and channel reporting assume
32-bit, destination alpha and dithering require explicit real semantics,
and original automatic texture quality is tied to selected color bits.
It is not an exact-color-equivalent switch. Never enable it silently or
count reduced texture quality as a memory saving. A separate original-like
optional 16-color profile would need user visual preference and real
native correctness/performance qualification. Current stock 32-bit
color, D16 depth, true 16:9 and original 4:3 remain unchanged.

## Independent settled 480p cross-check

After the genuine second combat/death recovery (connection ACK 1146)
and before normal Quit, positive 480p census records f3216–3456
span 68.789 host seconds. Both show 2,115 free stock physical pages;
CRT footprint remains 25,079,808 bytes (6,123 pages). Used CRT
19,949,464→20,081,272 bytes and free CRT 5,130,344→4,998,536
move within that footprint, with top free unchanged 66,848 bytes.
Named texture backing is stable at 149 live entries / 738 pages
(3,022,848 bytes); cumulative source uploads and subimages unchanged
1,593 / 236. There is no demonstrated neutral-scene physical leak in
this interval. Do not infer that all remaining CRT interior space is
reclaimable.

The qualified display owner difference between this 480p configuration
(1,238 pages, including the 300-page HAL predecessor) and 720p
(3,222 pages) is 1,984 pages / 7.75 MiB. Counterfactually holding all
other owners exactly fixed would leave only 131 pages (0.512 MiB)
from the observed 2,115-page 480p margin. This is not a measured 720p
scene or a minimum-memory claim; it is consistent with actual near-zero
720p startup margins. No additional independently measured disposable
large owner has been established. Preserve current color format, depth
qualification, fixed pool contract and original content fidelity.

## Current ordinary A02 rim and recovery headroom (07:30 ET)

The real rim checkpoint f3146 had 2231 free physical stock pages
(8.715 MiB free/55.285 MiB occupied). Actual unoperated rim interval
f3177–3373, t413.518–474.120, 196/60.602 host secs =3.2342
completed per host second, existing coverage oracle BELOW_SAMPLED_30,
min10s .82229, maxgap1.542. 44,296 draws/31,360 indexed,
zero new logical uploads but 96 actual subimages; physical
endpoint free2488→2671, minimum2231. Dynamic source, not identical
work each frame. Separately observed source timer calls3179→3369
+19 >400ms/+16 >=500ms across190 intervals, prior16 block
max1.320928s/current.272843s (descriptive single even snapshots).
Separate sparse source inclusive frame f3200→3328 eight samples
mean222.906ms, client132.498/UI45.908/present22.305/game13.378.

In the actual same current 480 scene, earlier free2928 pages and
rim low2231 would counterfactually leave944–247 pages after
the independently qualified 1984-page 720p fixed-display increase,
holding everything else fixed. This is not actual 720p gameplay
or a guarantee. Post genuine jump/recovery ACK885, complete
f3462–3710 t540.447–609.597 248/69.15s =3.5864/s, zero
uploads/subimages, minfree1414 endpoints2111; current physical
floors are nonmonotonic rather than a demonstrated leak. The
same fixed-display counterfactual would be -570 pages at that
minimum and 127 at latest2111; current occupied55.754MiB
at latest2111, still 5.754MiB beyond ideal50. Actual stock
720p continues to require independent headroom measures and
new successful real play. No large independently demonstrated
disposable owner or source timing/physics change justified.

Detailed disjoint-owner reconciliation: actual rim census f2990
free2488, CRT arena20,184,952/mapped4,083,848 footprint24,268,800;
f3110 free2928, same arena/mapped2,285,704 footprint22,470,656.
Mapped backing fell1,798,144B (439 pages) and observed free rose440.
f3230/3350 same CRT footprint/free2928, used20,615,000→20,844,008,
free1,855,656→1,626,648, top105,248→25,008. Nearby actual GPU
cache live176/backing559 pages unchanged, existing strict eligible0.
Actual normal A02 restore f3470 free2111: CRT arena+3,145,728B
(768 pages), mapped unchanged, live used −391,152B versus f3350.
f3533 mapped backing +1,052,672B (257 pages), free2111→1854
exactly; CRT footprint26,669,056, used21,205,064/free5,463,992,
top210,608 (non-top5,253,384 not proven physically releasable).
Nearby named GPU170/592 pages (+33), strict eligible0.
At f3773/3893 ordinary UI, footprint25,616,384/mapped2,285,704,
free1981. Real Quit displayed close status5/f3935/free4206
and mapped136/used12,081,992/free11,248,824 before next entry.
This proves normal pressure and cleanup, not a persistent leak.
Illustrative non-atomic separate-owner reconciliation f3110 used
13,456 pages minus fixed display1238, named GPU559, CRT5486,
original fixed pool4096 leaves2077 other; f3533 used14530 minus
1238/592/6511/4096 leaves2093 other. Existing stack/image/cache/
kernel owners leave approximately248/264 illustrative residual
pages, not an independently measured disposable allocation. Avoid
double-counting VM/CRT/pool, respect existing owner lifetimes.

## January 1, 22:55 ET: actual 720p ledge, repeated cold replay

Same verified HD-thumbnail 720p XBE and genuine earlier saved A01
ledge on a fresh exact private copy. No new source flags or state edits.
A separate host observer samples existing published numeric receipts
(memory, pool, source texture totals, audio cache split, frame timer)
with two equal bytes, exact named linker symbols, full identity/version/
width and even sequence. Host polling can affect throughput; do not
compare its timing causally to the ordinary runner. Original menu,
Load Game, My Game/Play and A01/sky ACK745; actual completed f672
matches HP52/pistol107/Nuke1 and same settled lower ledge. Actual f754
retains same pose/HUD. No input or capture in selected f674–750
(t183.527–267.664): 76 completed presents in84.137 host seconds,
0.9033/s descriptive, min549 free pages. Existing scope oracle HOLD
largest changed-receipt gap6.004s. No actual Xbox FPS result.

All following whole-memory samples are valid heap=1, matching arena
plus mapped, used plus free, before/after footprint, and same
available before/after. These are non-atomic distinct owner APIs,
not additive logical traffic and resident memory:

| Frame | Free pages | CRT footprint B | Used B | Free B | Mapped B | Top B |
|---:|---:|---:|---:|---:|---:|---:|
| 663 | 1626 | 19,136,512 | 17,158,344 | 1,978,168 | 104 | 52,864 |
| 671 | 686 | 23,064,576 | 21,102,744 | 1,961,832 | 3,403,912 | 29,600 |
| 770 | 419 | 23,744,512 | 20,526,136 | 3,218,376 | 4,083,848 | 29,600 |
| 837 close | 4403 | 19,660,800 | 12,632,264 | 7,028,536 | 136 | 64,992 |

f663→671: actual physical free −940p, CRT footprint +959p. Nearby
source texture metadata f664→671 decreases 2,363,392→2,277,376B
(−21p); these separate scope snapshots nearly reconcile physical
change but are not atomic. Actual audio metadata near those samples
shared decoded 18,706→2,157,308B, encoded2,987,212→2,947,249B,
private rings0→196,608B. The audio logical allocation is inside CRT,
not an additional independent physical charge; the specific owner
of the remaining CRT increase is not established. Later f671→770
CRT footprint +166p even though live used declines; mapped backing
increases679,936B (664KiB) and internal free increases. No demonstrated monotonic
leak. At true f770 low-sample free419p (~62.363MiB occupied). The
sampled source pool receipt was invalid in this gameplay window;
retained old numbers must not be called current pool usage. Keep its
original 16 MiB contract. Actual ordinary Escape completed named HD
row callback 746–749 despite this pressure; true normal Quit754–768,
map and sky save, terminal display status5/f837 free4403, mapped CRT
4,083,848→136B, expected new entry and first native 720p frame,
runner exit0. Cumulative GL1 unchanged from loading. Private master
remains intact. No new campaign progress from this neutral scope.

Source timer/caching within the selected actual play interval: exact
valid frame timer calls675→750, +60 intervals >400ms and +50 intervals
>=500ms out of75, zero backwards. Previous block max near end5,837,794
us (guest frame clock, not physical Xbox frame rate). Original source
cache valid f673→748, samples30→105: **75 actual aggregate scans**
across75 source frames. Matching items2647→2648, unloaded2530→2531
(95.6%), live117, eligible0. Existing default-off exact unloaded
numeric branch `DUKEMP_XBOX_SOURCE_CACHE_FAST_UNLOADED` (see
`port/tests/xbox_source_cache_fast_unloaded`) avoids general ledger
construction for zero-id slots after the same validated owner checks.
No change to cache cadence, eviction eligibility, resource lifetime,
pixel/geometry ownership or ordering. This workload supports testing
that existing isolated optimization for CPU overhead. A micro-test
or previously linked build is not evidence it improves whole game
frame time; matched actual source and native same-save diagnostic
comparison is required. No use of changed audio retention or
synchronization policy is justified by these observations.

## January 2: static-data owner triage

For the exact recovered ordinary stock 480p link, the linker map has
`.data` length 0x6696c (420,204 bytes) and `.bss` length 0xa3ca4
(670,884 bytes). Together these are only 1,091,088 bytes of virtual
section content; this is not a measured physical reclaim amount.
Ranking adjacent distinct data symbols in that specific map yields the
following large address spans (upper bounds on named objects; padding,
aliases or anonymous contents can share a span):

| Named owner | Adjacent address span |
|---|---:|
| Original prism3d input trigger array | 225,216 B |
| Original RGB add/sub/mul tables | 3 × 65,536 B |
| Original bind array | 43,008 B |
| Original light-set temporary array | 32,784 B |
| Existing knot-sharing scope scratch arrays | 32,768 + 24,576 B |

The trigger array is not safely replaceable with a sparse pointer map:
original `inp_trigger`, `inp_trigger_ptr2code`, `inp_trigger_impulsealias`
and `inp_trigger_command` use array element identity and subtraction;
`game_module.cpp` also subtracts the exported base. Both original API
header views expose the existing trigger layout. Preserving those
identities and normal keyboard/controller use is more important than a
speculative sub-225KB change. RGB arrays are original exported objects;
add/mul consumers remain in ordinary map/RGB operations, and even the
apparently consumer-free sub table is exported and initialized. Removing
an export, reducing ABI-visible layout, or substituting arithmetic without
a full parity/owner audit is not an acceptable shortcut. Knot sharing
scratch is bounded to the controller-load scope logically but its static
space has no physical release today; all of it is only 56 KiB.
No static object in this exact map is independently a multi-MiB saving.
Prioritize measured dynamic resource lifetimes instead; no source policy
change or physical recovery is claimed by this static triage.

## January 2: fresh ordinary starts and same-map restore pressure

An independent audit of the two fresh normal-entry stock-480 private
journals verified each retained stable source-owned receipt, exact raw
artifact digest and source-log ring geometry. Both started normally
from independent fresh test disks. No new memory observation or game
state was injected. Samples are completed status-3 display records,
not guaranteed fault-time minima; source and display acquisitions are
not simultaneous.

| Actual scope | Lowest sampled free physical pages |
|---|---:|
| R1 first A01 post-ACK, no same-map restore | 455 |
| R2 first A01 post-ACK | 526 |
| R2 first restored A01 post-ACK | 623 |
| R2 second restored A01 post-ACK | 500 |
| R2 third restoration through ACK (no settled post-ACK sample) | 632 |

R1's highest sampled occupied physical RAM was therefore not a
restoration requirement: at 455 pages free it occupied 62.22 MiB.
R2's overall 500-page low corresponds to 62.05 MiB occupied.
During the restore sequence free-page samples rebounded from 1428 to
1851, then 1038 to 1715, then 632 to 1396. This establishes variable
pressure, not a monotonic leak or a restoration-specific memory fault.
Original reload removes the old registered world and signals deferred
termination, allocates the replacement, and later disconnects the old
connected world. Actual source sequences 895–896, 1028–1029 and
1156–1157 establish allocation before disconnect, a possible
lifetime overlap, not its physical size or a safe forced-free policy.

The logical source-pool classifier invalidated before A01 during the
intro for both independent fresh runs. R1 last valid publication was
seq22, first invalid24; R2 last valid16, first invalid18. Subsequent
logical values are cached stale numbers, not live map or restore
accounting. The independent physical-page status remains valid.
There were no concurrent per-owner CRT/GPU samples in these capture
journals. Nothing here authorizes shrinking the original fixed pool,
forcing reclamation, or treating the invalid diagnostic as valid.
The 50 MiB target remains unachieved at these observed peaks.

### Detached SDK video/render code-size trial (not yet native)

The exact current hybrid original core already uses Os on 397
constructor-free source units and O0 on 198 constructor owners.
Reducing the remaining constructors indiscriminately had previously
removed required pointers. A separate read-only SDK owner audit found
that the pinned SDL video/render C objects were still unoptimized.
Bare Os/Oz was rejected because SDL's header would reduce the ordinary
assertion level when `__OPTIMIZE__` is defined. The detached builder
instead pins the verified original `SDL_ASSERT_LEVEL=2`, replays the
actual O0 source bytes (normalizing only the COFF timestamp), then
qualifies 23 explicitly enumerated video/render objects at Oz.
The five objects that failed conservative identity checks and the
video event stub are unchanged. All 83 other actual original SDK
archive payloads are byte-identical in the original 106-member order;
no input, audio, decoder, application object, or runtime source changed.

`port/tools/build_xbox_sdl_video_size_trial.py` is explicit, detached,
stock-profile by default and never stages game data. It requires the exact
pinned baseline SDK archive, compiler and ordinary link, first
reconstructs the entire original archive byte-for-byte then the
original PE timestamp-only identity, and rejects an actual owner,
nonselected symbol, public symbol, constructor or import mismatch.
The actual candidate retains original CRT entry, stack, 198 constructor
pointers and 88 kernel imports. Two independent strict link builds
completed. Selected raw code decreased by 234,773 bytes. Actual
mapped PE image decreased 5,386,240→5,152,768 bytes (233,472 bytes,
57 pages by static size) and actual XBE file 4,714,496→4,481,024 bytes.
These are measured linked sizes, **not** measured available physical
pages, frame rate or gameplay parity. The ordinary default remains
unchanged, and actual normal native comparison and physical console
qualification are pending. This modest candidate does not solve the
multi-MiB target deficit.

A separate read-only final artifact audit also decoded the actual PE
constructor sections: all 198 ordered pointer target name/owner
identities and zero sentinels match baseline in both candidate links.
Actual module table audit confirms twelve rows, 3,111 linked dynamic
API identities and 27 ordinary named writable receipt roots. The two
candidate PEs are byte-identical after timestamp normalization;
their private XBE digests differ in normal link packaging time.
Only selected SDL locals differ in the link map. The current native
comparison will use two independently copied matching, previously
verified stock-480 named-save test HDDs and the exact same asset disc
content, changing only the optional candidate XBE. Direct kernel
image-page measurement must be distinguished from free physical
pages and overall dynamic memory pressure.

### Actual matched stock-480 native image reduction

The baseline and the independent 23-member candidate each booted
ordinary entry from an exact independent copy of the verified
GraffitiRoof test HDD and the same stock 4:3 EEPROM and 26 original
data files. Their only executable difference is the guarded SDK
video/render trial. The prior source-only mapped reduction is now
independently demonstrated in the existing native kernel memory
census, without a new observer.

| Actual first mode-open scope | Baseline | Candidate |
|---|---:|---:|
| Initial retained physical pages available | 14,135 | 14,190 |
| Physical pages immediately before mode | 9,152 | 9,207 |
| Physical pages at mode complete | 8,214 | 8,269 |
| Kernel image pages committed (forced f0 census) | 1,314 | 1,257 |
| Kernel pool pages | 5 | 7 |
| Kernel stack pages | 515 | 515 |
| Kernel cache pages | 16 | 16 |
| CRT arena plus mapped footprint | 3,670,016 B | 3,670,016 B |

Both actual entry scopes have the same 2 MiB primary stack, same
16 MiB original game pool and same display-mode physical cost of
938 pages; both genuinely opened 640x480/pitch2560 with zero GL errors.
Actual committed image reduction is **57 pages / 233,472 bytes**, exactly
the mapped-image difference. Total measured available physical pages
increased by 55 in this particular matched early scope; the separate
kernel pool query differed by two pages. Both independent physical
query endpoints agree within each valid whole-memory census; the
separate categories are not an atomic allocation-attribution proof.
Do not generalize the 55-page free increase to every map or restore.
No boot-time host throughput, physical 30 FPS, 720p or full campaign
claim follows. Normal candidate gameplay and save/reload qualification
continue; the original production defaults remain unchanged.

### Native stock-480 matched gameplay and optional combined 720 link

Both ordinary test copies of the verified GraffitiRoof HDD followed
original Load Game / Play and rendered the same upper rooftop with
HP52, pistol107 and one Nuke. A genuine Right input produced the
original walk-off descent, followed by a grounded lower ledge under
the billboard and AC, in both runs. Independently reviewed B f1416
and f1441 had 2,885 and 2,863 available physical pages versus A f1160
2,734 and f1199 2,712; the 151-page free increase at both particular
observations includes dynamic layout/working-set variability and is
not all attributed to the SDK size change. The direct measured
committed image remained exactly 1,257 pages for B across the native
census and 1,314 for A. Do not extrapolate those matched frame
observations to another level or the whole campaign.

Candidate B's ordinary F5 reached original source748–753 with actual
thumbnail and both world saves. Genuine F9 confirmation at f1487,
second F9 source759/760 `load My Game q`, connect ACK889, visible
f1537 lower ledge with matching HUD, and a distinct real Left input
at f1554 establish the same normal save/reload and renewed control
scope as baseline. Camera and enemy positions vary; no exact state
identity is asserted from HUD alone. Candidate original Quit
source898–912 completed the complete module teardown and system
shutdown; terminal display status5, 1,732/1,732 completed presents,
zero accumulated GL errors, no retained display backing, 4,517
available pages, then expected fresh original entry. Baseline actual
Quit reached display status5 and expected reentry; its trailing
source unload messages were not retained. These are ordinary
stock-480 functional results, not full-campaign or physical-30FPS
qualification. User assets and save files were never published.

The same optional builder now also accepts explicit `--profile
720hal-r3`, requiring exact prior individually qualified normal HD
and three retained HAL-transfer owner identities, and replays that
baseline PE/map exactly before changing the same 23 SDK member
archive. Actual combined link passed all previous owner/ctor/import
checks and the existing independent module audit (12 modules, 3,111
API identities, 198 ctor slots, 28 receipt roots). Actual mapped
image 5,390,336→5,156,864 bytes, exactly 57 static pages, actual XBE
4,718,592→4,485,120 bytes. This is linked verification; actual native
720p memory and ordinary functional tests are separate. The prior
HAL transfer's intermittent final teardown scope is not presumed
fixed. The production default and all prior held paths remain
unchanged.

### Actual combined 720p normal startup

The combined optional build genuinely booted with the same exact
private saved-ledge HDD master and HDTV EEPROM as the previous
normal HAL R3 trial. All 26 game data files were independently
unchanged. Both actual source entry scopes retained the same 2 MiB
primary stack and 16 MiB original game pool. Actual matched initial
kernel/CRT census and first display/transfer receipts were reviewed
independently:

| Actual normal 720p scope | Prior HAL R3 | Combined SDK-size + HAL |
|---|---:|---:|
| Initial retained available physical pages | 14,132 | 14,189 |
| Available before 720 display mode | 9,149 | 9,206 |
| Available directly after mode | 6,227 | 6,284 |
| Native committed image pages, forced f0 census | 1,315 | 1,258 |
| Available after first HAL transfer | 7,127 | 7,184 |
| Actual HAL backing returned | 900 pages | 900 pages |
| f120 whole-memory available pages | 4,839 | 4,896 |
| f240 whole-memory available pages | 4,033 | 4,090 |

The true native image reduction is exactly 57 pages / 233,472 bytes
in addition to retaining the earlier separately qualified HAL
surface return. This is not an additional 957-page gain over the
already-transfer-enabled baseline. Both actual modes are 1280x720,
32-bit color/pitch5120, one successful mode, GL0, genuine first
completed present and distinct buffers. Initial CRT footprint
3,670,016 B, stack515 pages, cache16 and kernel pool7 are equal;
VM committed and reserved bytes each decrease by 233,472. The
f120 and f240 actual CRT footprint also matches in the compared
published scopes. Logical source-pool accounting validity and
later gameplay headroom must still be established independently.
This is actual early 720 native memory evidence, not a sustained
physical frame-rate or full game/campaign result. Production
promotion and loaded-world combined shutdown remain pending.

### Combined 720p saved Play, gameplay, quickload and Quit

Same actual native combined build and original saved-ledge master as
above. Normal menu Load Game selected the named My Game slot and
Episode Play; original source reached existing avatar/camera/HUD
and map connection ACK 745. Actual completed 1280x720 frame 5451
showed Duke on the lower billboard/AC ledge with HP52, pistol107,
and Nuke1. Genuine Left moved Duke toward the wall (frame 5473).
Normal F5 executed screenshot, map and sky save and all 64 original
thumbnail row reads/callback (source 746–751); completed frame 5490
showed PROGRESS SAVED. First genuine F9 opened the original
confirmation (frame 5501), second restored the saved world and sky,
with actual connection ACK 888. Completed frame 5531 showed the same
lower ledge and HUD values; distinct genuine Right input produced
frame 5553. This is normal live input and named quickload evidence,
not a fresh named-file byte audit or ordered campaign completion.

The independent matched load-frontier comparison found 499 uploads
and one subimage in both prior HAL R3 and the combined build.
Physical free pages at the closely matched whole-memory receipt were
1767 versus 1915, with image 1315 versus 1258 and CRT mapped bytes
3100776 versus 2732136; the 148-page difference is therefore not all
attributable to image size. Several subsequent completed display
samples at the same upload frontier were 1559 versus 1616, and
1557 versus 1614 at 506 uploads: exactly the 57-page advantage.
The combined game's available whole-memory sample after reload and
before menu was 1014 pages at f5579 (approximately 60.04 MiB occupied),
with 1258 image pages retained. The true 50 MiB target still needs
substantial savings; no sustained physical FPS claim follows.

Normal Escape saved the menu thumbnail (889–894), selected Quit
and displayed the original confirmation (5639), then genuine Y
invoked source Quit 897, saved both worlds and unloaded through
source 907. Terminal display receipt f5661/status5 had zero backing,
GL0 and 2816 available pages. Actual HAL close seq4/status3 records
no outstanding borrow, one close and 7,372,800 adopted bytes. A fresh
native entry stage7 followed with 14,194 available pages and a new
first-mode/transfer receipt (6288→7188); the host runner was then
stopped. Trailing source messages after 907 were not independently
captured: this proves the display/HAL close and actual new entry,
not a complete observed source log through final shutdown. The
production default remains unchanged; full campaign, 50 MiB and
sustained 30 FPS remain held. No original assets or captures are
part of this source checkpoint.

### Remaining physical budget at the sampled low-water point

At the valid combined f5579 whole-memory census, 16,384 total and
1,014 available physical pages imply 15,370 occupied (60.039 MiB),
10.039 MiB above the stated 50 MiB target. The actual CRT footprint
was 21,888,888 arena + 3,100,808 mapped = 24,989,696 bytes; the
allocator reported 20,459,032 used and 4,530,664 internal free,
with a 57,936-byte top chunk and 504 free chunks. Internal free
space is not equivalent to releasable physical pages. At native
Quit the mapped owner fell to 815,240 bytes and CRT used to
14,346,728 as regular teardown ran; that does not establish a
leak or earlier disposal opportunity.

The adjacent f5578 cache publication (t657.254 versus memory
t657.237; independently stable receipts, not atomic) reports
2,928,640 physical GPU bytes across 132 live cache entries;
97 referenced owners hold 2,629,632 GPU bytes, while 27 strictly
cold candidates hold 348,160 GPU bytes. Their additional 1,179,848
CPU bytes overlap the original source owner and cannot be counted
again as separate reclaimed physical RAM. The earlier f5568 cache
sample was materially different (2,396,160 GPU bytes; only 8,192
strict-cold GPU bytes). The adjacent earlier valid source-pool
receipt reports original 16,777,216 capacity, 10,645,156 used,
6,127,016 free and 2,401,064 largest free block. Reserved-pool
slack is not removable backing. Existing standalone image, typed
metadata and source lifecycle audits do not establish an additional
quality-neutral, safely disposable half-MiB owner. Do not sum
non-atomic or overlapping owner receipts, shrink the original pool,
or treat a transient allocator high-water as a proven leak.

### Isolated combined 1536 KiB primary-stack candidate (static)

The separately qualified existing 1536 KiB diagnostic guard can be
linked with the exact successful combined 720p HAL/SDK-size image
without altering original source or the normal 2 MiB default. Use:

```
python -B port/tools/build_xbox_combined_stack_trial.py \
  --workspace EXISTING_EXACT_WORKSPACE --out NEW_PRIVATE_OUTPUT
```

The build pins the original SDK, baseline combined archive/PE/map/XBE,
entry source/object and all three qualified HAL owners. It exactly
replays the ordinary entry object (timestamp-normalized) and the
combined 2 MiB PE, then compiles the existing entry with only
`DUKEMP_XBOX_PRIMARY_STACK_1536_DIAG=1` and pairs it with
`-stack:1572864`. The verifier finds the precise diagnostic guard
literal in read-only COFF data; its decorated symbol is the sole
entry object and link-map identity change. No new entry or removed
assertion is introduced. The remaining link inputs stay byte-identical,
with 198 ordered constructor pointers, 29 constructor sections and
88 kernel imports. The independent existing module/receipt static
verification also passed (12 modules, 198 constructor pointers,
explicit HAL receipt). The linked mapped image is unchanged at
5,156,864 bytes. PE reserve/commit are 1572864/4096; actual XBE
stack extent is 1572864. Exact linked XBE SHA-256:
`89f3e2f8813f7ea0d5cae393bf8ce8eb55985f20bea754c56f1f2f4707208c7d`.

The earlier detached source-shaped fixture measured 512 versus 384
actual stack RW pages and 545,444 bytes of nested observed depth,
leaving 1,027,420 bytes of lower margin with the 1.5 MiB reservation.
This suggests an independent additional 128-page owner reduction,
not an actual new native free-memory measurement. Entire campaign
maximum stack use has not been proven. Native game A/B, shutdown and
source-fidelity checks must occur before considering this candidate;
production sizing and all previously held paths stay unchanged.

### Native 1536 KiB boot comparison (same exact 720 saved profile)

Independent static review of all 43 actual entry-object COFF sections
found only the `.text` threshold byte (offset0x238, 0x20→0x18,
actual cmp $0x200000→$0x180000) and exact diagnostic read-only
literal data/its two symbol relocations changed. The earlier real
current-thread base/local/limit comparisons, branch and remaining
41 sections are byte/relocation-identical. The independent ordered
COFF audit read all 595 archive members and their exact original
198 constructor targets, 3,111 dynamic API identities, 12 modules
and 28 receipt roots including HAL; both real PEs passed. No
constructor or original guard was removed.

Only the new linked XBE was substituted in a private exact disc
copy; all 26 other input files were byte-identical. Native test
used the same immutable private saved-ledged HDD master and HDTV
EEPROM as the previous combined 2 MiB candidate. The original
normal entry genuinely ran and published a current kernel stack
span of 1,572,864 bytes with in-range real local address. Initial
native comparison of the two combined builds:

| Actual startup owner | Combined 2 MiB | Combined 1.5 MiB |
|---|---:|---:|
| Initial native retained available pages | 14,189 | 14,317 |
| Available before 720 display mode | 9,206 | 9,334 |
| Available immediately after 720 mode | 6,284 | 6,412 |
| Direct forced f0 kernel stack pages (all stack owners) | 515 | 387 |
| Native image pages | 1,258 | 1,258 |
| CRT physical footprint bytes | 3,670,016 | 3,670,016 |
| After the same HAL first-present transfer | 7,184 | 7,312 |

The actual native stack-owner delta is precisely 128 pages / 512 KiB;
image, CRT and display-mode cost remain equal at this matched initial
frontier. Both HAL receipts returned 900 pages and actual modes were
1280x720, 32-bit color, pitch5120, GL0. Later f240/f360 samples retained
128 more available pages and 128 fewer aggregate kernel stack pages;
f120 transient total availability was 128 fewer despite the smaller
stack and equal CRT footprint. Do not attribute all dynamic availability
to the changed stack owner. Original menu and the saved slot were
visible on the candidate. Live 720p saved gameplay and later shutdown
need their own checks; full campaign stack safety, production promotion,
50 MiB and sustained 30 FPS remain unverified.

At normal saved Play the 1.5 MiB candidate reached the same source
existing avatar, camera/HUD and sky setup, ACK745 and actual native
f647 at the lower AC/billboard ledge, HP52/pistol107/Nuke1. At the
closely comparable 499 completed upload frontier, A f5430 free1915
(2 MiB) versus B f616 free1953 (1.5 MiB), image1258 in both, stack
611→483 and CRT mapped bytes2,732,136→3,100,776. Thus the observed
38-page net gain is consistent with the 128 stack page change and
90-page mapped CRT difference; do not count both as gain. Later
completed display frontier at 499 uploads A1616→B1760 free, then
506 uploads A1614→B1758, GL0. Matched dynamic gains of 144 pages at
those narrower points are not entirely attributable to the stack.
Actual Left400 reached the same wall f660 and genuine F5 succeeded
source746–751 map/sky and thumbnail rows; f696 showed PROGRESS
SAVED. Original F9 prompt f726 was genuinely shown. The second
F9 confirmation restored original sky from saved file (884–885),
with connection ACK888 and actual completed f771 at the same wall
with HP52/pistol107/Nuke1. Normal later shutdown and cold named
file verification remain separate.

The later genuine Right input produced distinct post-F9 f820 with
the same HUD. The independent first-epoch census ended at f856
with 1,079 free pages at both endpoints, stack483, image1258,
CRT25,776,128 bytes (used21,038,264, internal free4,737,864,
top20,512). Final completed-display f858 had GL0 and 1,079 free
pages (59.785 MiB occupied, 9.785 MiB over target). The earlier
2 MiB comparison's lowest whole census was 1,014 pages, but these
are distinct dynamic histories; only the 128-page stack owner
difference is exact. All nine valid 1536 KiB first-epoch whole-memory
samples retain the 128-page stack reduction, including the matching
later 96-page worker increment.

The runner was externally interrupted at the turn/service boundary
with no source Quit, display status5, HAL terminal close or fresh
entry publication. Do not interpret that as an original game exit
or stack fault. After confirming no original guest process remained,
the actual modified HDD was preserved and copied separately for
an ordinary cold-launch test (the immutable starting master stays
untouched). A cold-copy restoration alone is not clean-quit campaign
acceptance or independent named-file byte verification.

### Actual separate 1536 KiB cold-copy restore and normal close

The quiescent modified HDD from the interrupted first epoch had
SHA-256 `0edcf7fdc43071ab1589820f39fde76ecf7028efab18da969093613378bc8482`.
An independent copy was booted with the same exact candidate XBE,
26 unchanged data files, HDTV EEPROM and original entry. Actual
cold entry span1,572,864, available14319, f0 kernel stack387 and
image1258; HAL returned 900 pages (6414→7314). Original menu Load
Game → named My Game → Episode Play (f439/f507), source ACK745,
actual f575 returned directly to the previously saved wall with
HP52/pistol107/Nuke1. Genuine Right180 changed position/facing
(f592) without a new save; two original F9 invocations showed
f604 confirmation, original saved sky restored878/879 and ACK882,
then actual f684 returned to the previous wall with equal HUD.
A distinct Right90 after restore produced f711. These are positive
ordinary cold-copy saved-game and further quickload observations;
no independent byte-level named-save audit or prior clean-quit
checkpoint is inferred.

Ordinary Escape saved the original 64-row menu thumbnail
(source883–888). Quit selected through the actual menu and YES
confirmation f789; genuine Y invoked Quit891, map/sky saves895–896,
module unload897–901. Actual terminal display f797/status5 has
797 completed equal to 797 attempts, no GL errors, zero backing,
3210 free pages. Actual HAL seq4/status3 recorded one successful
close, zero borrow, 7,372,800 adopted bytes and 3210 free pages.
A new original native entry stage7 followed with real 1.5 MiB stack
bound and retained14322 pages, then actual new f0 image1258,
kernel stack387 and same HAL+900 (6416→7316). The tool captured no
trailing source shutdown logs after901; observed close/new boot is
not a full source shutdown marker assertion. The host then stopped
normally. This separate run does not retroactively qualify the
first externally interrupted shutdown.

All valid first-epoch memory samples retained stack483 after worker
creation, image1258. At f735 free967 pages (60.223 MiB occupied),
CRT footprint25,710,592; lowest sampled completed display 1029
pages, independently non-atomic. Despite the exact fixed stack
saving, this later dynamic low-water was worse than the earlier
2 MiB run. It is not a demonstrated leak or source parity defect.
The 50 MiB target and sustained hardware frame rate remain open;
no new production default is selected.

### Remaining SDK code-size scope, read-only follow-up

The exact native HAL R3 map links 68 SDL2 archive members.
Excluding video/render/audio leaves34 linked members with
107,521 raw code bytes, including input/event/controller,
thread, allocator and timer owners whose behavior must not
be casually changed. Eight generic utilities total20,063
raw code bytes before any feasible optimization. Other
surveyed actual linked nonvideo/nonaudio SDK groups remain
small (pdclib33,314 raw code, winapi27,314, nxdk513,
automount248, remaining HAL3,563, xboxrt2,911). Even gross
aggregate including sensitive members is only175,384 raw
code B, not independently recoverable pages. No material
>=0.5 MiB candidate. Existing detached video/render
allowlist and original assertion/owner/constructor/import
guards remain unchanged. Do not expand that verified
profile indiscriminately or claim these gross sizes as
possible live RAM release; current memory deficit is
multi-MiB and this is not the priority.
