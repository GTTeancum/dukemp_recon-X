# Optional vertex stage loan from an existing small texture page

The actual R20 native game stopped trying to allocate a 160-byte vertex
packet with zero physical pages remaining; allocating a separate page is
unnecessary when the already qualified small texture owner has a suitable
unused contiguous slot. This diagnostic lets the existing serial vertex
staging owner borrow one exact free slot from an already allocated small
texture page. It never creates a page and never aliases a live texture.
All original vertex copying, fences, enabled attributes and draw calls
remain unchanged.

One reserved owner token in the same exact registry identifies the stage
slot, independently of texture names. True source texture owner queries
include that occupancy: deleting a texture cannot claim or release the
shared page while a stage slot is live. A borrowed stage has only its
actual slot capacity, not page-wide write access. Stage retirement releases
the page only if it is genuinely the last live slot; otherwise the page
remains owned. A pointer which is not the exact active slot is rejected.
If no appropriate existing slot is available, the original dedicated
stage allocation remains the fallback. Existing unselected owners are
unchanged.

Explicit game option DUKEMP_XBOX_STAGE_SHARED_SLAB=1 requires the existing
small storage, stage capacity and pressure candidates. The map verifies
all 23 original texture definitions plus the eight explicit queries and
ownership exports. A stage growth status6 records the borrowed owner;
actual fresh physical allocation counter does not increase.

## Actual detached native qualification

```sh
port/tests/xbox_shared_vertex_stage/build.sh /path/nxdk /path/pbgl \
  /path/llvm/bin /new/private/out
```

Actual 64 MiB Xemu PASS317, terminal duplicate 84-byte receipt
SHA-256 434a6ceb83acc1d3d511e189b55fa3666eb263c8f3fa3f0b5ec0797d5d642153.
A real 300-byte loan occupied a 512-byte slot with no physical allocation
(14916 pages before/after). Deleting its only other real texture left
the page alive; all 300 stage bytes remained intact. Actual final stage
release returned exactly one page (14916→14917). Second loan and
non-owner pointer were rejected. The actual original compatibility draw
of six vertices used 128 bytes in a 256-byte slot with free pages
14917→14917 and zero fresh stage allocations. Real red GPU numeric
readback matched; three actual texture byte readbacks were unchanged,
and original context close and owner clearing passed.

This is a precise proof of shared backing and the measured small draw,
not a guarantee that every retail vertex request fits an existing free
slot. No game content, executable or firmware is distributed.
