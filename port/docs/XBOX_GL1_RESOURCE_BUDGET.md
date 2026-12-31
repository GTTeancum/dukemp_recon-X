# Native GL1 resource-budget candidate

Actual source progression on 64 MiB:
- v4 default source pool: PBGL used 1366 pages from 1642 pages free before
  mode to 276 after; 52 free by the intro UI.
- v5 original explicit 32 MiB pool: 13016 pages before pool, 4816 after;
  PBGL 4382→3016, 1221 at fifth real present. Natural actual logo screen
  captured, then menu_nuke loaded; later only 4 pages free and real
  Granny geometry owner faulted.
- v6 original-source-compatible 24 MiB pool actually reached the normal
  main menu, with actual screenshot. The source pool was about 6.06 MB
  used, 19.1 MiB free; native display receipt reported 677 physical pages
  free. This is the stable menu candidate. No new resource changes are
  required merely to reproduce that achievement.

This independent candidate preserves source texture contents, mip order,
client arrays and final source filtering. The original GL1 method already
determines actual mip count; the target-only overlay sends the real PBGL
expected-mipmap parameter before original uploads, eliminating base-level
copy/reallocation when later source mips arrive. The backend's twelve
mip slots fit the full 2048..1 chain; the physical query may report 4096,
but the original renderer exposes the honest complete-chain compatible
limit. Original source mip skipping chooses the appropriate level; no
generated substitute is used.

Large temporary BGR/packed-pixel conversions (at least a page) use real
dedicated native VirtualAlloc reserve+commit, then actual VirtualFree
release after PBGL's synchronous upload. Existing small scratch stays on
the normal heap. Already-ready RGBA and opaque RGBA→RGB8 are handed
directly to PBGL. Contiguous GPU array staging grows only if the genuine
draw extent requires it; actual live/peak reservation is recorded.

The candidate's resource receipt contains format/size/real page counts
only, no actual game pixel content. It records attempted/successful
texture and update stages, original source input byte count, temporary
allocation type, genuine before/after conversion/upload/release page
snapshots, actual GL error and live/peak staging allocation. Status5 means
an actual scratch allocation failure, not successful conversion.

All three original GL source units compiled with this target-only overlay,
and the resource owner compiled strict Pentium III COFF. The independent
native Xemu resource diagnostic passed **21/21 actual checks**. It uploaded
eight real mip levels of synthetic 128×128 BGRA pixels with the actual
expected-mipmap parameter enabled. The base conversion committed 65,536
scratch bytes, with physical free pages 14,451 → 14,435 (conversion) →
14,413 (upload) → 14,429 (release): all sixteen real scratch pages returned.
A same-size subimage also returned sixteen pages. Texture deletion returned
physical free pages to 14,450. Both actual GPU color readbacks were orange
RGBA `0xff0080ff`; the genuine staging allocation was 80 bytes, one allocation.
The test does not use any original game data or establish level-playability.

Native diagnostic XBE SHA256:
`3d652bf841d5b18eba473218c702987c9c653c409e2d838d57c797c01a2c0ced`.
XISO SHA256:
`584a9dd4cb9381644822d1be0cdc72703f3011736e38af7a89c6b9cabe9b44c2`.

The verified v6 menu and v10 normal New Game path precede this candidate.
The standalone result qualifies the new owner; actual source use and
level allocation behavior require a new natural game run.
Rebuild the synthetic diagnostic with

```sh
port/tests/build_xbox_pbgl_smoke.sh NXDK PBGL LLVM_BIN NEW_OUT resource
```

The source build also includes the Xbox-only `xbox_texture_overlay.json`
in its original GL1 overlay generation and its configure dependency list.
The final native link copies `xbox_gl1_resource_receipt.h` along with the
other platform headers. Host renderer selection is unchanged.

## Actual native first map view alignment fault

V13 ordinary New Game reached the original e01_intro avatar and
HUD script, then held on loading with 697 actual presents. The
actual stack is within the verified 2 MiB primary stack
(0xd0075000..0xd0275000), not the decoder thread. The captured
native CONTEXT shows exception C0000005, EIP 0x001a2744 and saved
EAX 0x02b16dd8. Exact same-image source/map/disassembly identify
make_level_view in the existing port/functions/map_e.cpp receiver:
MOVAPS 0x20(%eax),%xmm1 during four->z lane store. The effective
address 0x02b16df8 is 8-mod-16, which is invalid for MOVAPS. The
older CR2 value is not the actual operand for this alignment fault.

Native Clang i386 MS aggregate ABI requires alignof(spheres_t)=16,
size80, z offset32 despite the source floats_t typedef align4.
The pinned SDK ordinary dlmalloc family defaults to 8-byte
alignment for 32-bit pointers; the existing source uses realloc
for all sphere arrays. Fix the shared allocator contract rather
than suppressing the geometry, or masking the access violation.
Actual aligned allocation and a native source rerun remain
required before claiming the source fault resolved.

## Actual normal-game texture conversion failure (08:04 ET)

V32 used the clean all-pack analog-only HAL, the ordinary game entry and
real USB keyboard menu selection at normal difficulty. Native game audio
continued through 6,515 genuine mixer calls. The original 3D story
rendered, followed by genuine Return and the original TV intro UI command
at source log serial573. The last observed resource receipt showed
284 completed uploads, no observed GL error and 200 available physical
pages. The earlier 282/282 result was a separate run; no missing upload
is inferred from either sampled receipt.

The unchanged actual abort path persisted a bounded source-owned reason
in a private 152-byte version-two file, read back on the genuine restart.
The record had matching run token, checksum, thread28 and complete literal
length29: **texture conversion allocation**. This is the existing shared
GL1 adapter's explicit failed temporary conversion allocation, not an
audio or emulator attribution. The exact failed request size was not
sampled before the abort; the last completed upload is not that request.

The live texture census at the last sampled event accounted for 7,566,328
bytes of image payload in 7,671,808 physical bytes (105,480 bytes padding).
The source pool's last sampled free/largest values were 1,227,844 and
1,227,484 bytes, respectively. These are samples, not proof of the exact
allocator state at failure. The next shared adapter change must qualify
bounded intermediate conversion storage and preserve original texture
dimensions, channels, 16-bit packing, mip levels, filtering and final
pixel contents. No quality reduction or skipped failed texture is valid.

No first playable map or campaign completion is claimed. Native XBE
SHA256 `92770badd4d99cbd5200c6cb0a966aa90f579802ff48124a1e3962579bbbe66b`,
XISO SHA256 `fcd6fefdef2cb8c69cb57c01b97d46fe8e25f2dbd86595f377efcef289e04c2d`.
Original game assets, native artifacts and persistent diagnostic file
remain private.

## Bounded lossless texture conversion (native numeric PASS, 08:16 ET)

The shared GL1 adapter now uses one 4 KiB aligned static conversion buffer
for eligible large converted images and ordinary source level-zero
subimages. It allocates the exact existing native texture/mip storage
through the original PBGL image operation and submits real tightly packed
row groups or horizontal segments with the source pixel math shared by the
unchanged whole-image path. Conversion preserves the original native
RGBA8/RGB8, RGBA4, RGB5 and RGB5_A1 pixel encoding, alpha treatment,
dimensions, explicit mip chain and partial-update geometry. Direct uploads
remain direct. Auto-generated mipmaps retain the original whole path;
an actual mip-state query error is recorded and held, not cleared and
ignored. Unqualified nonzero-level subimages retain the prior path.

The independently run host fixture used the exact pinned PBGL swizzle
source and actual shared conversion helper with ASan+UBSan at O0 and O2:
both passed 920 scenarios, 274,740 bounded spans and 280,271 guard checks.
These cover RGB/BGR/RGBA/BGRA, five internal format layouts, rectangular
mips, horizontal segments and partial updates; this is host parity.

Independent native baseline and candidate numeric fixtures both passed:
25 and 27 checks respectively, all nine explicit non-square mips,
12 actual texture readbacks / 371,372 exact synthetic bytes each, zero
mismatches, and all 14 actual GPU pixel samples exactly identical.
The 256x128 converted base image temporary scratch changed from 131,072
bytes (32 actual committed temporary pages) to 4,096 bytes of existing
static scratch (zero additional transient pages). The genuine 43-page
persistent texture allocation remains. Actual candidate 32/32 base
chunks, 9/9 final non-power-of-two subimage chunks (whole size30,900,
max used3,708 bytes), eight horizontal chunks, eight RGBA4 chunks.
Final chunk receipt had six successful logical chunked uploads, zero GL
error or missing completion. No texture quality or media changed.

Reproduce the source check and build the native candidate:
```sh
sh port/tests/test_xbox_gl1_pixel_swizzle.sh PBGL NEW_HOST_OUT
sh port/tests/build_xbox_pbgl_smoke.sh NXDK PBGL LLVM_BIN NEW_NATIVE_OUT chunk
```
The native smoke test's 200-byte receipt records actual numeric comparisons,
resource and chunk ownership only. Both owner-linked variants were
run natively; the baseline adapter is the preceding source revision
(216e1543bd660960727e7ac374389f00352048fa). This does not yet verify
the first playable game level or a complete campaign. V33 normal game
rerun is required before claiming the V32 allocation failure resolved.

## Actual next allocation boundary (V34, 08:22 ET)

The normal V33 game reached the original story and TV transition through
genuine input. The failed conversion allocation hold changed to the
existing texture upload/release abort, with 83/83 previously observed
chunked uploads and 282/282 previously observed total source uploads.
V34 persisted the numeric resource and chunk owners at that exact abort:
source texture name95, level0, 512x512, original RGB unsigned-byte source
786,432 bytes, native RGB8 (4 bytes per pixel), exact full storage payload
1,048,576 bytes. Actual GL error 0x0505 (GL_OUT_OF_MEMORY) in the real
storage call before any conversion chunk was submitted; source upload
attempt285/completed284, chunk attempt85/completed84. Both actual before
and after-storage physical snapshots were **five free pages**. The new
4 KiB conversion workspace remained bounded and did not allocate full
scratch. Native 256-page persistent storage is still required. At least
251 additional free pages and a suitable contiguous allocation are
needed at that exact point.

The next work is source-owned renderer/cache lifetime and platform
allocation efficiency, not changing resolution, detail, format or
skipping the texture. No first playable map or full campaign yet.

## Native source-owner cache measurements (V35/V36, 08:30 ET)

V35 measured the original engine's actual renderer cache after the
ordinary render/present and before the original command dispatch.
The complete valid sample covered five actual source slabs / 1,280
slots, 727 source image items, 635 unloaded and 92 live, all 92
referenced. Actual resident physical bytes 7,696,384; zero conservative
unreferenced candidates, 26 source-dependent/noneligible items. The
subsequent same real 512x512 RGB8 storage request failed at 197 free
pages. Different natural render/audio timing produced a different
available-page count than V34's five; no claim of fixed allocation slack.

V36 tested a guarded shared source render-state update to touch each
actual active source image via the original `ci_get_hw`, refresh stale
numeric texture names from their real owner, use the original upload
and bind path for dirty or new images, and retain unchanged binds when
the actual owner is identical. No texture was evicted. The complete
native post-present sample at 213 free pages found 93 live referenced
source image items, 67 strictly eligible CPU-retained referenced items
with 6,070,272 resident bytes, and 44 not touched in the current
actual source ticker with 2,465,792 resident physical bytes (602 pages).
This is a real cold cohort, not a demonstration of reclaimed memory.
The same later 512x512 persistent storage call failed with 212 free
pages, no conversion chunks submitted. The next candidate must call the
original source owner's hardware-free callback at a safe frame boundary
only for proven cold CPU-retained items, verify actual page release and
source identity, and permit the genuine source reload/rebind as needed.
No backend unilateral deletion, no mid-draw reclaim, no quality reduction.

Both private measurement variants left the original source checkout
unchanged. Independent host sanitizer tests at O0/O2 passed 1,048,576
classification cases plus aggregate and untouched rejection checks.
No first playable level yet.

## Actual source-owned cold reclaim (V37, 08:38 ET)

The private normal game run used the guarded current source ticker and
actual source LRU chain to recycle strict cold CPU-retained referenced
textures after the ordinary render/present, before original commands.
Every actual callback uses original hw_free and verifies source CPU
identity/refs/group/links, real source hardware ownership cleared and
actual backend slot absent. At sampled frame110/ticker109, six real
callbacks completed six source and six absence checks, returning 380,928
physical bytes (93 pages) with measured available pages421 ->514.
16 cumulative actual callbacks/completions were recorded. A separate
native source-style release and rebind fixture passed113 checks with
8,617,984 exact synthetic bytes and true numeric ID reuse; see
XBOX_TEXTURE_REBIND_QUALIFICATION.md.

The original TV transition then advanced to a different real allocation
failure: source texture6, 128x128 RGB8, 65,536 native bytes/16 pages,
actual GL0x505, one free page, before any chunk. Source upload280/279
and chunk86/85. The preceding transition burst consumed the measured
512-page reserve; a small in-flight free-page snapshot is not the
pre-command reserve. This is further actual source progression but not
a playable level. The next private general reserve candidate is 768
pages, with the same source eligibility, pressure check, callback and
bounded cap. No direct backend deletion or quality reduction.

## Actual reserve and code footprint follow-up (08:44 ET)

V38 used a general 768-page pressure reserve with the unchanged original
source-owned cold LRU callback and bounded cap. It completed 43 actual
source-owned frees/identity checks/absence checks. The final pre-command
frame had 750 free pages and no remaining strict cold candidates;
the subsequent actual TV burst completed another source upload beyond
V37 and then failed a distinct 512x512 BGRA-to-RGBA8 native 1 MiB
storage request with 221 pages free, GL0x505 before chunks.

V39 retained the same source policy and independently built the known
size-optimized hybrid C++ core, preserving original constructor-bearing
O0 units and the exact source overlays. PE SizeOfImage decreased
5,963,776 to 5,758,976 bytes (50 mapped pages). The actual early native
source run had roughly 49 more free pages at matching early stage;
the final same 512x512 storage request failed with 246 free pages.
At least ten additional pages and suitable contiguous storage are still
required in that run. No first playable level or campaign claim.

V40 used the independently native-qualified app-only 256 KiB playback
worker with the same V39 hybrid optimized core and reserve768. Actual
normal game SDK and app mixer thread receipts confirmed the 262,144-byte
worker with actual ongoing callbacks. Source LRU completed 25 actual
callbacks; at final pre-TV frame109 eight valid original callbacks
released 516,096 bytes (126 pages) and measured free pages650 ->776,
with 16 cold owners sampled before reclaim. This stopped at the general
target, retaining some legitimate cold cache rather than reclaiming
every available item. The subsequent source burst completed six additional
resource uploads compared with V39, then failed a new 512x512 BGRA-to-
RGBA8 storage attempt (source287/286) at actual free247 pages, GL0x505,
no conversion chunks. Nine additional pages and suitable contiguous
storage remained required. General reserve can absorb efficiency savings
by retiring fewer cold items; it is not a fixed physical memory gain
at the next source allocation. V41 tests the general reserve1024
with unchanged source ownership/current-frame protection to preserve
more headroom, not a one-off TV or texture rule.

## Reproducing the source-owned cache candidate

The source-only candidate is available behind the explicit Xbox core
CMake option DUKEMP_XBOX_SOURCE_TEXTURE_CACHE=ON. Its source patch
preserves the original src checkout and uses the shared source cache
header and renderer frame-boundary include. Select
DUKEMP_XBOX_SOURCE_CACHE_RESERVE_PAGES=512, 768 or 1024 (the current
candidate), with the same 32-callback per-frame bound. The clean game
builder detects the opt-in core setting, generates the same exact
named numeric cache owner from the pinned public PBGL lifetime source,
and verifies the 23 original texture symbols, two owner queries and
census have one linked owner. Without the opt-in the existing game
build path is unchanged.

The project's actual overlay generator and pinned target compiler
successfully reproduced both affected source compilation units.
V37/V38/V39/V40 native evidence establishes source-owned callback
retirement and real rebind prerequisites; the optional generalized
reserve is still a candidate for native level/campaign qualification,
not a claim of complete game acceptance. Original game data remains
user supplied and private.

## V41 actual further TV render progression (08:55 ET)

The generic 1024-page reserve, same real source-owned LRU callback,
size-optimized hybrid core and independently qualified 256 KiB app
playback stack reached a genuinely later native render boundary.
The formerly failing 512x512 BGRA-to-RGBA8 1 MiB storage request
completed: actual chunk87/87, name5, all 256 chunks, zero GL error,
free pages414 ->158 (actual 256-page backing). Additional original
source renderer activity reached 150 actual presents and 351 successful
logical source uploads (V40 stopped at286). The original TV UI command
at source serial568 is still the last observed source log; this is not
first playable level evidence.

53 actual cold source-owner frees completed. The final valid sampled
source cohort had 622 image items, 565 unloaded, 57 live referenced,
29 dependent/noneligible, strict CPU-retained28/6,819,840 resident bytes,
zero current-ticker cold. Total measured live source texture backing
8,720,384 bytes. New exact failing allocation: name26 level0 256x256
RGB-to-RGB8, 262,144 native bytes (64 pages), actual free24 pages,
GL0x505 before any chunk; source352 attempts/351 completed.
At least 40 additional free pages and suitable contiguous storage
remain required. No further cold source owners could be reclaimed at
the observed final boundary. The next independent work concerns
legitimate port memory ownership and actual draw-use qualification,
not quality reduction or eviction of currently protected textures.
## V42 actual command-buffer measurement (09:00 ET)

V42 retained the existing 512 KiB nominal PBKit push buffer and observed
actual public pinned PBKit source pointer extents only, without reading
commands or changing submission/reset behavior. The named numeric owner
reported 36,288 completed blocks, 140 source resets and 140 software-head
returns, zero invalid samples and zero overruns. Maximum completed end
and maximum reset-entry offset were both 141,132 bytes; maximum single
block 484 bytes. The backing request was 532,480 bytes (nominal 524,288
plus the existing 8,192-byte padding). These are source software-pointer
observations, not GPU completion acknowledgments.

The 256 KiB nominal candidate leaves 121,008 bytes beyond the observed
maximum plus four bytes for the existing source reset jump. Its exact
prospective backing request is 270,336 bytes, 64 fewer 4 KiB pages.
This supports a separate native lifecycle test before any game candidate
is accepted. It does not yet establish high-water behavior across the
remaining campaign; 128 KiB is below the measured extent and is rejected.

V42 also included the native-qualified lazy store backing. The actual
ordinary launch reached 139 presents and 345 successful logical source
uploads, then held on a genuine 128x128 RGBA storage request (65,536
bytes, 16 pages, nine available), GL0x505 before chunks. The required
minimum is seven additional pages, subject to suitable backing. Source
log remains at the same TV UI command; this is not playable-level proof.
Normal run timing and residency differ, so V41's 351 uploads and V42's
345 uploads are separate observations, not a deterministic regression.

## Actual public PBKit size lifecycle qualification (09:06 ET)

An independent standalone native fixture (no game data) called the
public `pb_size` setter before actual display open, using consecutive
512 KiB warm-up, 512 KiB baseline, 256 KiB candidate and 512 KiB reopen.
All 294 checks passed: 6,144 real draws, 24 presents, 72 exact RGB
readbacks with identical red/green/blue values. Every cycle reached
62,128-byte source software-pointer extent; no invalid/overrun samples.
After the first warm-up, all three cycles started and closed at 15,801
available physical pages. The baseline and reopen opened at 14,467,
the candidate at 14,531: exactly 64 more actual physical pages. Direct
actual owner allocation queries returned 532,480 / 270,336 / 532,480
bytes. This qualifies the isolated public setting and repeated lifecycle,
not usage across all game levels. V43 is the ordinary full-game candidate
with only that source-independent public setting changed from V42.

The normal V43 candidate reached 170 actual presents and 324 completed
logical source uploads. Genuine push owner: nominal 262,144 B, backing
270,336 B, 39,424 completed blocks, 171 actual source resets and software
head returns, peak completed end and reset entry 141,132 B, max block
484 B, zero invalid samples and overruns. The previous 512x512 storage
request succeeded with all 256 chunks. A later genuine 256x256 RGB8
storage request required 64 pages, with 42 available; GL0x505 before any
chunks (minimum 22-page deficit). The final source cohort had 51 live
referenced textures, strict retained24 / 6,385,664 physical bytes,
zero strict cold; 53 actual cold source-owner frees total. Different
run timing changes its residency and upload counts; no first playable
level or full campaign is established.

Reproduce the separately qualified sizing fixture with
`port/tests/build_xbox_pbkit_size_smoke.sh NXDK PBGL LLVM_BIN NEW_OUT`.
The exact public pinned source is copied, not modified in place.
The generator emits only the software-pointer extent observer plus
an optional fixture-only allocation query; the linked-owner verifier
checks all 32 original PBKit symbols and 36 imports, plus the named
numeric diagnostic (and the fixture query only in the fixture).
The fresh fixture build passed the exact owner-map checks.

The game build exposes the explicit `DUKEMP_XBOX_PBKIT_PUSH_KIB=256`
opt-in. It invokes the documented public setter before actual PBGL
initialization and links the identical diagnostic owner to qualify
further campaign command usage. Absent the option the ordinary prior
default remains. No change to visual fidelity, texture precision,
source cadence or existing reset/wait policy.

## V44 current draw-use and ZIP ownership measurements (09:17 ET)

V44 kept all original draw/ticker eligibility and used the same
qualified 256 KiB PBKit push candidate. It reached 171 actual presents,
344 completed logical source uploads, and then a new genuine 256x256
RGB8 262,144-byte storage failure: 64 pages needed, 16 available,
GL0x505 before any chunk. Minimum deficit 48 pages. No first playable
level. Actual PBKit peak remained 141,132 with zero invalid/overrun.

A read-only shared source draw-use marker sampled actual image-item/
manager and numeric live texture identity after genuine renderer
state setup and original ci_get_hw. All 23 captured stable v3 samples
had valid source metadata and exact drawn/current-only/cold partition
sums (count, physical and CPU bytes). All 23 had zero current-ticker
only items. Final sample: 29 strict retained items, all 29 actually
draw-state marked, 6,828,032 physical / 4,891,784 CPU bytes, zero cold.
No evidence supports broadening eviction to these currently protected
owners. Eligibility and reclaim logic remain unchanged.

A separate ordinary ZIP inode create/release aggregate verified 13,571
actual source-created/live entries, no released entries, begin=end,
active=bad=0, 597,124 inode bytes (44 actual usable bytes each) and
379,988 separate private bytes (28 each). This is 977,112 bytes of
actual usable allocation, not the corresponding physical page cost.
A future compact lifetime candidate requires independent real native
allocator tests; no owner change was made in V44.

The optional diagnostics are reproducible with Xbox core options
`DUKEMP_XBOX_SOURCE_DRAW_MEASURE=ON` (requires the existing source
cache option) and `DUKEMP_XBOX_ZIP_LIVE_MEASURE=ON`. The project's real
overlay generator reproduced the exact three target COFF objects for
gl.cpp, rend_if.cpp and vfs_zip.cpp, byte identical after timestamp
normalization to the actual V44 test owners. The game builder adds the
explicit standalone draw-marker owner only when the core option is on.
The marked receipt is ABI v3, 176 bytes; the ZIP aggregate is 60 bytes,
two identical reads with begins=ends and active=bad=0. No game asset
paths, file contents or arbitrary heap traversals are reported.

## Actual disposable vertex staging retirement (09:23 ET)

The independent native synthetic fixture passed all 14 checks.
A 58,320-byte staged vertex array occupied 61,440 physical bytes;
a real fenced retirement restored exactly 15 pages (14,370 to 14,385).
A different real 256x256 RGBA8 texture then consumed 64 pages. Smaller
array and indexed draws restaged in a single page, preserving four
exact numeric red/green/blue GPU readback results. Actual texture
deletion restored 65 pages, final staging retirement one, followed by
ordinary display close.

Normal V45 independently exercised the shared staging owner at actual
source pressure after the existing checked glFinish. A fresh level0
texture27 needed 16 pages; 6 were available. The real source retired
58,336 staged bytes / 61,440 physical bytes, measured 6 -> 21 free
pages, and the subsequent 128x128 image completed all 16 chunks with
no GL error. A later distinct 128x64 RGBA texture needed 32,768 bytes
(8 pages) with no free pages before the attempt, and failed GL0x505;
the staging owner was already absent, no further retirement claimed.
The run reached 337 successful logical uploads and 164 presents and
was not first playable.

Reproduce the detached fixture with
`port/tests/build_xbox_gl1_stage_smoke.sh NXDK PBGL LLVM_BIN NEW_OUT`.
The fresh source builder passes the exact texture-owner link check.
The optional game step `DUKEMP_XBOX_STAGE_PRESSURE=1` calls the same
general disposable staging owner only on a genuine base-storage
physical deficit, never inside a subimage or existing texture owner.
Shared free-page query reports genuine success separately from zero
available pages. Original texture dimensions, actual GL upload,
errors, active array registrations and next real restaging are
unchanged. The normal fresh build with both this option and the
qualified PBKit candidate passed all existing owner-map verifiers.

## Explicit 1280-page reserve comparison (normal-entry R17)

Optional target 1280 retains unchanged source image eligibility, original
hardware LRU order and release callback, and the same strict frame boundary,
postcondition checks and 32-callback bound. Default remains 1024.

At the actual corresponding intro frame, R16b target1024 sampled 503
available pages and five eligible cold source owners. Three original
callbacks retired 2453504 bytes, leaving 1102 physical pages. Later
ordinary New Game reached original intro HUD script665, then failed a
128x128 RGBA8 full mip chain (22 pages required/21 available after actual
15-page staging retirement). This was not first-level control.

R17 target1280 sampled 504 pages and five eligible cold owners.
Four original callbacks retired 3502080 bytes, with all four source
postconditions and absence checks true; actual 504 to 1359 pages.
The additional callback retired an exact 1048576-byte owner (256 pages).
This did not guarantee later headroom: the run subsequently held on a
texture conversion allocation with actual zero free pages, before source
intro camera/HUD evidence was recovered in that run. Preserve this
negative normal-entry result; the target is not a campaign solution.
No change to original game material, texture quality or pool size.

## R28 actual repeat of the existing 1280-page reserve candidate

With R27's exact platform objects and every original archive member
unchanged except the source `042_rend_if.cpp.obj` reserve constant,
strict linked 12-module/198-constructor/3111-API and 13 receipt-root
audit passed with mapped image unchanged. Actual R28 source cold
callbacks 3/3 at the final sampled pressure frame, free1019→1532
(2101248 bytes of original source-retired backing), total7/7. Later
normal New Game allocation texture85 RGBA8 256×128 still needed32
pages with two free; the same later owner as R27 (three pages free).
The general larger reserve remains an explicit candidate, not a
standalone solution or production default.

## R44 normal saved-roof and combat/reload audit

Actual later Easy roof run final 4,216 presents, 985 texture uploads
and 10 subimages, 1,112 free pages, 122 source cache owners/1,994,752
bytes and 123 PBGL census names including the default, same physical
backing. All 995 logical resource operations completed, GL errors zero,
200 DXT allocations and 859 uploads error zero, 29/29 reclaim callbacks.
During ordinary F9 reload the actual sampled inventory fell to one
default texture/4,096 bytes, 161 allocation/160 free events, then grew
with the real restored world. Fresh census snapshots require matching
sample-event and event counts; all such observed snapshots' net counts
match actual live names. No monotonic PBGL backing leak was established.

Earlier actual Easy combat/reload reached 4,979 presents, 6,502/6,502
resource operations, 831/831 source reclaims and actual floor238 free
pages. At a sampled near-low point 237 live owners held 2,199,552 bytes
but only three cold releasable owners/102,400 bytes. Existing
observe-source-cache scans intentionally run every frame under the
1,024-page pressure threshold. Actual frame3151→3854 had 703 scans
over 703 frames; 123 observed snapshots held 6,144 item slots.
103/123 observed snapshots had no cold owner. This is measurable
resource churn and scan work, not a timing profile or proved CPU
bottleneck. Current late-roof final1,112 pages is healthier. Adjacent
valid audio-cache samples also show real kept-byte variation, while
encoded storage/ring budget stayed fixed; do not attribute whole
physical-page variation to one owner. A stale/invalid pool receipt
is not contemporary live ownership evidence. Preserve current quality,
reserve and reclamation behavior; evaluate existing aggregate census
and timing only on separate matched normal resume tests if actual
pressure recurs. No speculative memory optimization was activated.

R45 ordinary two Graphics Accept restarts independently showed
mode-page cost exactly938 each (initial9403→8465, reopened2768→1830),
actual same 640x480x32, and fresh texture census close live0/physical0
with allocations equal releases (271/271 then337/337). Post-reopen
ordinary default backing and actual later uploads returned, no GL
errors. The narrower earlier R44 696-page decline over a stationary
120-second window had fixed measured graphical inventories and all
known scratch/backing counters, so a general GPU leak is not established.
Use aggregate kernel/allocator census on a disposable matched
saved-pose benchmark if recurrent pressure merits further study.

### Optional same-draw exact UV-view staging sharing

The original renderer can select the same source coordinate view for
multiple independently transformed texture units. The default staging
path packs it separately for each enabled unit. The experimental
`DUKEMP_XBOX_STAGE_UV_DEDUP=1` option shares only the exact same enabled
8-byte UV pointer and stride **within one staged draw**, with common
first/count. Each original extent check still runs before sharing;
all distinct, shifted, strided-differently or non-UV attributes retain
independent storage. Every texture unit still binds its own actual
pointer and retains its original texture matrix. The original prior
GPU-completion fence, ownership and release paths are unchanged.
Unset or 0 keeps the original code path. No original source or texture
format is changed. No production activation is implied.

Independent synthetic host O0/O2 UBSan passes each cover 381,082
checks, 3,888 layouts, 1,560,384 compared logical bytes and 9 rejected
extents, with no actual game/media data. The pinned target compile
of current published compat source compared same-path baseline/OFF
41,757-byte COFF objects byte-identical; ON 42,001 bytes, all 129
external definitions/import names and types identical. This verifies
compilation and packed layout, not actual GPU parity. Prior R45
observed maximum stage request was 27,232 bytes; no sample proves
retail same-view frequency or a physical-page reduction. Native
multi-unit numeric parity (distinct per-unit matrices, shifted/stride
controls, indexed ranges and release/reopen) remains required before
any production activation. Do not treat this as the source of the
previous measured memory decline.

### Optional append-only staging epochs, zero extra backing

Actual normal R45 linked GL1 staging calls real PBGL `glFinish`
(flush and wait) before each nonzero staged draw, since the same GPU
visible arena was overwritten. The checked native dual-buffer swap
also waits for actual idle. This is a plausible serializing cost,
not an established timing attribution. The original game timestep
cap is not a wait and remains unchanged.

`DUKEMP_XBOX_STAGE_APPEND_EPOCH=1` requires the existing explicit
checked capacity and pressure owners. OFF remains original. It uses
only the same actual checked capacity, never a guessed whole shared
page, and monotonic disjoint 64-byte-aligned fresh subspans; ordinary
16-aligned but non-64-aligned owner falls back to the original fence.
Real completion and error check still occur before any region reuse,
original logical growth, stage pressure retirement and close. The
existing fenced drop resets the cursor; a client-binding reset does
not. Extra padding never grows backing. No new physical allocation,
GPU polling, matrix/index/format or game timing change is introduced.

The pure synthetic immutable ledger checks 288 draws across six
capacities, plus exact tail fit, growth, invalid/overflow cases and
padding fallback. Host O0/O2 compile/runtime and pinned i386 O0/O2
COFF static tests pass. Full pinned current target compat baseline
and OFF 41,757-byte COFF exactly equal; ON 43,296 bytes and combined
UV+epoch 43,556 bytes, all previous129 external names/types preserved
and four new read-only diagnostic literals only. Missing required
owner flags reject at compile time. Actual native queued pixel A/B,
release/reopen and matched throughput qualification are still required;
no production activation, native speed gain or campaign claim.

### Detached UV GPU A/B gate: baseline held (Dec 31)

The synthetic `build_xbox_gl1_uv_gpu_smoke.sh` builds distinct
OFF/ON fixtures against pinned native indexed/texture owners. Both
linked and verified exact original 23 texture and 10 array exports
plus scoped fixture owner queries/range export. Neither uses game
assets. OFF XBE abe50d0a3d565c07746c9f521be45dec9a1554cc24e53dcaafe44d925e302036;
ON XBE ed4bcd2b1863a8ca7fa74ae72c86b7f285c166828f14ec0677e70fa140588fca.

Actual OFF native terminal receipt duplicated exactly (2828 bytes,
seq2/status2, checks1575/hold1576). Four actual original synthetic
texture readbacks passed, 1539 packed attribute comparisons/14,364
bytes passed, independently calculated stage request14,384 equals
actual, and physical16,384 bytes with actual four-page decline.
Original active unit3/client unit2 retained. The FIRST actual numeric
RGB sample was white `0xffffff` rather than expected red `0x0000ff`.
No complete row, no present or completed lifecycle is claimed. This
is the unchanged baseline, not an observed alias candidate failure.
ON was not run. Investigate the baseline synthetic texture-combine /
state path without weakening numeric expectations or enabling the
candidate; no native parity or retail savings claim.

### Detached append-epoch A/B gate: baseline partial pass (Dec 31)

`build_xbox_gl1_epoch_smoke.sh` builds a synthetic fixed texture,
queued geometry, and fixture-only stage counters using the existing
pinned triple-color owners and stock index path. Both arms linked;
exact original texture exports and owner queries verified. OFF XBE
e83d0e0e22314253aca84f9a5153607e2c95225154361e0b617d59e0cf844cc0;
ON XBE4f66290284e4d328e836ad7f9775e07f3ac14a2848104212de0fc2f6fa0082ad.

Actual OFF baseline completed the entire first 128 queued stage draws
with immediate CPU source-array overwrite and all129 independent
numeric pixel reads, one checked 4096-byte staging owner, 128 stage
completion fences. In phase2 the second numeric sample failed:
actual duplicated 124-byte terminal seq2/status2, checks138/hold139,
131 reads total, one mismatch, no completed phase2 lifecycle. The
candidate ON was not run. This is a stock-index baseline hold, not
an observed append-epoch regression. Keep numeric expectations and
real completion semantics, classify the existing backend or fixture
path before another separately qualified variant. No native epoch
performance/production claim.

### Independent corrective qualification (not a default change)

The UV baseline white result identified a client-state handling defect
in the pinned public backend: per-unit texture-coordinate client flags
must remain independent of ordinary client flags and server texture
state, including on repeated legal requests. The exact source-pinned
`prepare_xbox_pbgl_client_state.py` separates those owners and makes
unchanged requests no-ops, retaining the normal changed-only dirty
updates. No original backend failure is rerun. UV GPU fixture now
requires explicit corrected public client-state owner; original numeric
pixel oracle is unchanged. Both corrected fixture arms link with all
32 public API/state names exclusive to the corrected owner, 9 constant
names and 15 imports identical to the pinned object. Actual corrected
OFF must pass before the alias candidate is run; no production change.

Append-epoch baseline partial result exposed a separate fixture-only
coordinate error: the existing pixel readback is top-origin for one
row, so the synthetic projection now explicitly matches that convention,
using top-origin projection and row-dependent alternating colors in
both geometry and independent oracle. This prevents a vertically
mirrored color grid from passing. All required phase2 colors, exact
stage and fence counts, and GPU ownership expectations remain unchanged.
Rebuilt both fixture arms; actual corrected baseline/candidate results
are separate from the prior partial pass.

Actual corrected top-origin append-epoch native OFF **PASS205** and
ON **PASS205**; two identical124-byte terminal records per arm, seq2,
status1, hold0. Both have172 genuine stage draws,176 exact numeric
GPU pixel readbacks after queued batches, zero mismatch, four logical
growths and zero remaining cursor/capacity at terminal. Actual stage
completion fences: OFF172, ON8, with164 fresh disjoint staged draws
ON (95.35% fewer stage fences for this synthetic workload, not total
GPU waits or game FPS). Actual small/same owner one page, big/retired
two pages, release returns two pages, exact three allocations and
6000-byte stage peak in both. Actual physical before/open/close
16189/14522/15857 pages and second close15857 match both arms.
OFF XBE899ea5cb1ecc5d2fe475aaf0fb8463ed2585fee11362efae376e1a3792ed1908;
ON XBE7fbe6d6499e5b975ea55de2380e46c160fe327056a0052d942fe4ef62afc8b0a.
This establishes detached stock-index, ordinary triple, checked
capacity owner GPU parity for the tested sequence only. Combined
production shared-slab/indexed/dual configuration and actual
normal campaign frame cadence are still unqualified. Default OFF.

Corrected-client-state UV OFF actual native result still held at
first numeric check1576 (1575 passes), duplicate receipt status2.
Actual first pixel changed from white under the uncorrected owner to
black `0x000000`, independently expected red `0x0000ff`; the 1,539
packed attribute comparisons/14,364 bytes, stage request14,384,
physical16,384, four texture readbacks and independent selectors
remain valid. This removes neither the numeric test nor the remaining
texture-matrix/combiner question. The UV ON candidate remains unrun;
no alias parity, production activation or savings are inferred.

### R46 normal isolated combined-owner candidate

Private R46 link changed only actual R45 GL1 compatibility object,
retaining its pre-existing source and numeric failure breadcrumbs.
No UV alias option, corrected-client-state owner, heap policy change
or aggregate census is included. Exact original 66 inputs plus two
USB inputs pinned; source header6b94e82a..., generated private
source SHA256 d934cf7fb04358e0d2ee59006a233a3a9a07436d91ab4bf3dd9a8e0cd55d8b11.
Same-method OFF matches baseline; ON normalized COFF44746 bytes
SHA93a1159bede8f96ed4bee8d3957c838354d810ae9ce7393ca892c73201754463.
82 existing external definitions/49 imports retained, exactly four
new read-only diagnostic strings. Isolated actual link retains all
26,969 prior public identities, other private symbols and constructor
spans, existing actual checked dual, shared slab and indexed owners.
Private XBE c95d4d8baa5500398050ed00b631b0278bfa7ed0d8df76a970b7bdf5310da6a0,
ISO 3fcb465bb28a22ce5f1bf0afd951c6a0b7b8f5fcc469d48fa1567f0848099495.
All26 original nonexecutable input files byte-identical, kept private.
Ordinary actual source boot stage7 14,386 free physical pages and
unchanged 1,179,648-byte primary stack, original 640x480 normal
main menu, genuine Play slot1 source ACK745 and rendered first map
HP17/ammo18. Actual F9 confirmation restores slot2 source ACK882 and
completed submitted frame2352 on dark rooftop HP24/ammo77/Nuke1.
This qualifies natural startup/load/rendering of the combined owners
at these actual checkpoints, not yet forward movement or campaign
exit. Source and default settings remain unchanged.

Observed ordinary R46 slot1 stationary host sample 2044→2203 actual
completed presents in19.672488 seconds (8.08/s), draw calls
85,685→130,572, existing source backing same1,941,504 bytes; available
1670 pages at both endpoints, keyboard paired5/5 unchanged. This
was ordinary same-pose observation without actual framebuffer reads
during sample. Prior ordinary R45 slot1 historical 2227→2324 in
19.009737s (5.10/s) used screenshot captures and separate host runs;
not controlled timing A/B and not a speed improvement claim. A matched
serial normal R45 window with the same sampling cadence is still needed.

Actual same saved slot2 stationary observation: completed2442→2858
(+416) over58.628950s, 7.0955/s host throughput; 114,190 draws,
88,379 indexed draws, 3,142,927 vertices, no new texture operations;
source backing2,076,672→1,863,680 (52 pages retired), available
1285→1337 (minimum sampled641), unchanged paired keyboard7/7,
actual same pose at submitted2352 and2924. No strict matched R45
benchmark yet. Actual further native movement/combat and multiple
ordinary pause/resume/thumbnail reads succeeded. Final6209 presents,
1,854/1,854 texture operations GL0, strict reclaim508/508, 924 free
pages final display, no persisted allocation abort. Normal candidate
still opt-in; actual dual/small/shared/indexed stage paths exercised
in genuine gameplay, no complete campaign or real hardware claim.

### Combined R46 visual parity hold

Further normal R46 cold shed-roof restoration, gap crossing, ladder
and next-building mantle succeeded with actual original controls and
later genuine save. However two accepted actual submitted frames
(3871 and5717) during ordinary menu/HUD transitions showed transient
visible polygon corruption; settled3958 and subsequent ordinary
frames clean. At3871→3958, +87 completed presents, 22,961 draws,
20,532 indexed, 571,531 vertices, no new upload/subimage/stage growth
or further source reclamation, GL0, 1035 free pages unchanged. This
establishes actual observation and temporal association, not cause.
Do not infer correctness merely from clean receipts. Default epoch
remains OFF; the candidate cannot be promoted as visual parity until
compared against the ordinary R45 owner from the same later saved
pose, without deliberately reproducing a failed or invalid path.

Private actual submitted buffer duplicates at3871 (two copies) and
5717 (three copies) each match byte-for-byte within their respective
frame; clean3958 three copies also match. This confirms the observed
transient rendered pixels rather than a single stale capture anomaly.
No user-facing image proof requested or delivered. Final R46 second
run5885 completed presents, 1503/1503 resource operations GL0,
89/89 keyboard down/up and no malformed/drop/error, 1026 available
pages at final display. Closed externally after latest ordinary save;
not a clean quit or visual parity assertion. R45 baseline replay from
that same saved position is in progress, no new output-quality claims.
