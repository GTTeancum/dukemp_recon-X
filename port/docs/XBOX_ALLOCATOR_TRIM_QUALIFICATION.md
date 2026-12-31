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
