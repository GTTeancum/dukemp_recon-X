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
