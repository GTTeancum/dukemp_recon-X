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
