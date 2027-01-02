# Detached observation of redundant HAL color surface

The user supplied an independent source review identifying the SDK
HAL restoration/debug framebuffer as a potential large independent
owner: 1,228,800 bytes (300 pages) at 640×480 and 3,686,400 bytes
(900 pages, 3.516 MiB) at 1280×720×32. This fixture tests that
hypothesis **without freeing or transferring any owner**, changing
sync/fences, reducing quality, or executing original game assets.
It reuses the exact verified D16/dual-color PBKit, PBGL, allocator,
display and system owners from the ordinary link, with all existing
strict compact-mip and color-owner checks. Only synthetic geometry
and a numeric sentinel in the otherwise separate HAL allocation.

```
build.sh NXDK LLVM NEW_OUT PBGL VERIFIED_D16_LINK
```

After real first checked present, validate the real debug allocation
size, disjointness from contiguous dual color extent, same runtime
mode and actual retired scanout through the existing public numeric
owner. Place a distinct deterministic pattern over the exact separate
HAL allocation. Draw 12 ordinary real red rectangles over alternating
blue/green background and present using the existing checked display
path. Verify center/corner RGB, actual retired front after every
present, both color surfaces used and zero observed HAL scanout samples.
Compare the full sentinel extent, then restore a black synthetic debug
surface and run the unchanged checked close, including existing vblank
and DMA checks. Repeated 640→720→720→640 actual mode lifecycle. No
additional hardware writes, debug pointer redirects, owner transfers,
per-frame fence changes or assumption about unseen intermediate vblanks.

## Actual qualification (January 1, 23:22 ET)

An initial fixture held at its first independent triangle color check
(check13), before a full sentinel check. That was not evidence of a
HAL mutation. The second fixture uses the independently proven exact
orthographic rectangle/readback shape and records actual RGB values.
Own linker map explicitly proves real HAL `nxdk_hal:video.obj`, actual
D16 `glReadPixels`/`glFinish` and the exact existing checked PBKit owner.
Actual detached 444-byte terminal receipt sampled twice equal, seq2,
status1, **293 checks, hold0**, 4 cycles, 52 retired scanout observations
in total (both actual fronts in each cycle), zero HAL range scanouts,
96 exact RGB reads, 48 real draws, 52 real presents, all 2,457,600
32-bit pattern words / 9,830,400 bytes unchanged. Original existing
close checks both pass all4, same HAL allocation stays live after
close. Actual native host exit0. No original game data or content.

| Cycle | Separate HAL surface | Dual color extent | D16/D24 depth | Available pages open → close |
|---|---:|---:|---:|---:|
| 640×480 | 1,228,800 | 2,457,600 | 1,228,800 | 14,950 → 15,888 |
| 1280×720 | 3,686,400 | 7,372,800 | 1,851,392 | 12,966 → 15,288 |
| 1280×720 repeat | 3,686,400 | 7,372,800 | 1,851,392 | 12,966 → 15,288 |
| 640×480 repeat | 1,228,800 | 2,457,600 | 1,228,800 | 14,950 → 15,888 |

The two 720p repeats have identical open/close physical totals; returning
to 480p returns another600 pages because HAL retains the smaller
restoration surface. Exact synthetic fixture XBE SHA256
`f229ffb3e258201a2c26b744dcdeae50acb4b4b6754004b14cdc34150a79e6b7`.
This establishes actual independent allocation + lack of writes in the
observed synthetic scope, not that original game never logs to HAL,
not continuous scanout coverage, nor any achieved 900-page saving.

## Separate ordinary game observation (default OFF)

`DUKEMP_XBOX_HAL_SURFACE_MEASURE=1` explicitly requires the existing
checked combined D16 + dual720 + wrapped/small storage profile.
`prepare_xbox_hal_surface_measure.py` pins the exact generated display
source SHA256 and inserts only calls after actual completed present,
before existing checked close and after close success. A one-byte
source mismatch is rejected. Under default/explicit zero the normal
build source generation is unchanged. The extra optional included
owner queries the exact HAL and actual runtime color allocation size
and disjointness, scans existing retired front metadata at completed
presents, and fingerprints the HAL extent on first completed present,
sparsely at 120-present boundaries and before original close. Publishes
only aggregate counts/equality and existing sampled available pages,
no pointer, pixel bytes or digest output. A matching fingerprint is not
proof against a transient write subsequently undone. The observer
never changes allocation, game state, timing policies, render/shader
commands, or existing checked-close behavior. Its elapsed time must not
be used for performance comparisons.

Current ordinary observed-profile full link passed all existing pinned
owner guards. Core archives held unchanged; of 58 compared previously
generated platform C/C++/headers/includes, only the display owner
changed, one new observer include. Existing display exported symbols
retained, one numeric receipt plus five existing SDK/PBKit imports
added. Private test XBE SHA256
`fed0dfe2507ab10bc174811c3ceb92f4a0314b35524264b382c214b109e4ae63`.
The actual ordinary game observation is in progress; no ownership
release/transfer implementation or native game allocation saving yet.

## Ownership design checkpoint, not implemented

Pinned SDK HAL `lib/hal/video.c` owns `framebufferMemory` separately
from `_fb`. Its public `XVideoSetFB` also writes the scanout register;
therefore calling it during active dual rendering is not a valid
pointer-only ownership transfer. `XVideoInit` blanks before freeing
the old allocation. Pinned PBKit allocates both color surfaces in
one contiguous 16 KiB aligned owner, `pb_OldVideoStart` retains the
restoration address, and its current checked close requires the old
HAL allocation to be disjoint and still live. The existing close
sequence subsequently frees the entire PBKit color extent, then
restores the video start address: simply aliasing PBKit's live base
or silently freeing HAL would produce a dangling restoration owner.

Any separate test candidate must explicitly distinguish owned versus
borrowed HAL references, validate real allocation base/size/mode,
retain the existing original checked completion/vblank/idle/DMA rules,
transfer only at an actual safe completed present, and retain the
color allocation as HAL-owned at ordinary close **before** any
irreversible GPU destruction. Cancel or hold if preflight fails;
never double-detach/adopt or free an interior pointer. The existing
SDK `debugPrint`, `debugClearScreen`, and `debugAdvanceScreen` refresh
their cached pointer from `XVideoGetFB`; actual GPU error paths can
invoke debug display while the title is live. Ordinary game writes,
error paths, repeated mode switches, and the 900-page actual physical
return must be independently tested before production promotion.
The original HAL surface is currently retained. No changes to held
append/epoch, cache eviction, fence or other synchronization lanes.

## Actual ordinary 720p read-only observation (23:28 ET)

Private ordinary same-save 720p build, no ownership changes. Native
source menu, actual My Game/Play, source A01/sky ACK745 and completed
f460 same ledge HP52/pistol107/Nuke1. Actual F5 source746–751 both
world saves and row callback; genuine F9 prompt and second F9
ordinary saved-file restore including sky source884–885, ACK888,
actual f533 same ledge/HUD. Escape889–894 returned original menu,
normal Y/Quit897–911 saved both worlds and unloaded modules.
Actual terminal observer seq1292/status1, one mode, 644 completed
present samples, **7 full-extent fingerprint checks, zero changed
fingerprints, zero observed HAL scanouts, zero invalid checks**,
close attempts/success1/1, inactive0. Actual independently reported
HAL3,686,400 bytes and dual color7,372,800 bytes throughout. Display
terminal status5/f644/free3,800, cumulative GL2 (loading/restore,
not a zero-error run), then expected new stage7 and initial 720p
completed frame, host exit0. True recorded low memory in ordinary
play/restore means ownership saving would be useful; this read-only
candidate actually retains all HAL pages. Original master unchanged.
This is positive evidence for the independent owner design, not a
continuous scanout proof or authorization to drop its restoration
contract. Next: strictly isolated transfer/adopt fixture, negative
lifecycle checks, then actual normal game; leave default path unchanged.
