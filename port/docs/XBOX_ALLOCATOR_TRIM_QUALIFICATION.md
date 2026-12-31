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

## Fresh compressed-storage pressure (R42)

R41 actual heap summary showed 3,196,888 free CRT bytes, top338,608
and only90 physical free pages at present410; later genuine compressed
256x128 texture661 failed with8 free pages. Exact whole-VM owner release
means a free-byte or top-size figure alone does not prove that trim can
reclaim any pages. The existing default-off heap-pressure candidate
is factored into one fresh-storage helper. Ordinary direct textures
retain the original minimum2-page threshold and full logical mip size.
For the existing dedicated compressed owner, pass the checked complete
chain bytes after the actual stage retirement and original glFinish;
even a dedicated one-page deficit is real. Only live physical shortage
triggers the existing public locked dlmalloc_trim(0), once per attempted
fresh level zero, no extra retry, no changes to allocator, heap or source
texture. Measure actual footprint before/after and available pages;
independent observations are not an atomic attribution. Zero stays zero.

Numeric exact-source admission fixture O0/O2 UBSan PASS13, synthetic
owner only: one-page dedicated vs direct, no deficit, existing owner,
nonzero level, invalid extent, query failure, direct full chain22p
and compressed full chain6p. Native R42 XBE SHA256
3c54d23056a45183dbf66becfad9623533b2747192a32f3f18bbde11421a5836,
sole platform xbox_pbgl_compat.obj changed, mapped1289 unchanged and
24 prior receipt roots+1 unique ordinary writable heap trim receipt,
12 original modules/198 ctor and ordinary API identities. Actual native
pressure trial still required; default off.

R42 save-HDD copy booted the real original demo002 and briefly showed
actual Load Game focus, but before menu selection completed another
original dedicated BC3 256x128 texture103 failed GL1285 at7 free physical
pages. Last stable heap-trim receipt sampled before the fault was
untouched; the post-reboot fatal copy also zeroed. The real short
pre-abort sampling interval did not establish whether trim ran or
physically released memory; no success or negative trim-return claim.
The preserved independent test save was read by separate native metadata
fixture successfully; menu/attract-demo pressure remains distinct from
file integrity and load behavior. Next separate allocator-threshold
candidate is based on actual native A/B results, not a change to texture
quality or to this optional trim owner.
