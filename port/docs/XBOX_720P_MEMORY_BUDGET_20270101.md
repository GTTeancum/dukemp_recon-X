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
