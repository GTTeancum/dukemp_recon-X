# Original-quality unified-memory budget

Target: preserve the original game's quality/behavior on a 64 MiB Xbox.
The original Windows game ran within its 64 MB RAM requirement. Port-side
resident code, stacks, CPU/GPU unified allocations and backend lifetimes
must be measured rather than treating this as a game-content limitation.
Low texture detail is a diagnostic only, not the intended final quality.

## Measured facts (not estimates)

- Native total 16,384 physical pages of 4,096 bytes. Current verified
  original-source pool baseline is 16 MiB. V17 explicit original -nosound
  diagnostic rendered the intro/story, naturally entered the first map path
  e01p01_a01, then held at original bmem allocation. Not sound-enabled or
  completed gameplay proof.
- Actual PBGL mode startup typically consumed about 1,365 pages (5.33 MiB)
  in prior tests. This includes video/backend allocations. The actual
  128x128 full-mip resource fixture consumed 22 texture pages and genuinely
  returned all 16 dedicated 65,536-byte conversion-scratch pages.
- Actual sparse PBGL baseline warmed close lost 65 pages vs empty close
  one. Confirmed correction same native fixture 19/19: both warmed
  closes lose zero; actual two-texture payload query 524,288 vs old
  262,144. See XBOX_PBGL_TEXTURE_LIFETIME_FIX.md. Normal V20 source
  link all21 allocator/all23 PBGL owners passed before interruption;
  its source wiring is durable at e528b1ef..., but no fresh ordinary V20
  native run or whole-game memory improvement is yet proven.
- V18 default sound path actual cache split: 4,554,324 decoded bytes all
  referenced, eligible0, decoded-only0, encoded copies3,598,445,
  ring0, 18 shared referenced voices. Actual SDK playback thread2 MiB,
  decoder256 KiB. SDK real paused buffer submission/WaitDevice hold,
  app callback0; latest observed headroom54 pages (not automatically
  fault-time memory). Lower soft cache target cannot free referenced
  sounds. Preserve original sound. Xemu issue #1529 documents matching
  AC97 limitation; physical Xbox sound not yet proven.
- V19 actual graphics UI slider reached minimum by real keyboard then
  actual mode restart, detail cvar still0, visual slider restored full.
  Pages1664→2370 through restart are not proof of reduced detail or
  detail savings. Original accept may normalize device before detail
  assignment; actual old device string unknown. Next normal UI test
  checks actual source identity and repeats ordinary Accept if required.

## Port-side measurement order

1. **Real texture residency/page cost.** Current allocation-size fixture
   a34a3833... source only, native-unverified; first qualify actual known
   owned-base MmQueryAllocationSize semantics vs page deltas. Then optional
   same-render-thread sparse-safe census of each actual allocated PBGL
   slot's payload, total and real query size; default and shared palette
   separate, no double-counted interiors, pixels or arbitrary pointers.
   Report CPU table requested bytes and true stage arena separately. Many
   small native contiguous texture allocations may waste per-allocation
   pages, but cumulative mip uploads (355 prior) are not live names.
   Current bridge supplies matching RGBA/packed16 to PBGL's direct swizzle,
   avoids fallback second conversion malloc; the dedicated temporary
   release was actually proven. Do not infer duplicate conversion waste.
2. **Vertex staging high-water retention.** Existing shared arena grows
   but releases only at mode close; bound maximum 65,536*(12+12+4+4*8)
   =3,932,160 packed bytes. Known separate fixture only80 bytes, current
   game live/peak not established. Existing receipt records actual
   staging_live/peak/count. Measure at real story/level transition before
   change. Both original target draw dispatches stage/rebind; optional
   range disabled. If material, qualify generic trim after completed real
   present+glFinish, preserving original array descriptors. Detached test:
   large real draw→small completed frames→actual free→subsequent exact
   GPU rebind/readback and page deltas. No forced game resource release.
3. **Necessary playback stack.** Exact pinned SDL external callback
   stacksize0 uses NXDK XBE default2 MiB; actual own receipt confirmed.
   Shared CPU mixer fixed4 KiB float buffer and small scalar paths,
   actual decoder separate explicit256 KiB. Conservative candidate
   512 KiB only for exact known no-conversion-stream app playback callback
   could reclaim1.5 MiB (384 pages), not guaranteed. Prove exact compiler
   stack usage and actual detached CPU mixer/native512 KiB thread high-water
   markers with synthetic nonmusical input, then actual SDK own stack
   receipt. No HAL faking, no change to unrelated capture/internal clients.
4. **Triple-buffer color storage is not a quick fix.** Exact pinned
   PBKit BackBufferCount2=three color buffers; actual pitch2560×480×3
   aligned allocation3,686,400 bytes (~900 pages) alone, plus depth/push/
   other native resources. One full-quality buffer theoretically saves
   ~1.17 MiB, but physical back-index and ready/vblank queues hardcoded
   modulo3, no public buffer-count setter. A single count modification
   is unsafe; separate proven GPU/scanout redesign required.

Continue source-faithful native optimization from measured ownership and
real release evidence. No new production behavior in this audit, no quality
compromise, no protected media, no fake thread/device or game progress.
