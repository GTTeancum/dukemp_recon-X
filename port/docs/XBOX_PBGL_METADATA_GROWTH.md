# Ordinary PBGL texture metadata growth

Pinned PBGL 017ab17c4530bf3e2ad446a50de9b18ea6011548 stores CPU texture
metadata in a heap table. Four actual texture-unit records retain
pointers into that table. Original glGenTextures may relocate the
table without rebasing those pointers. The clean candidate reserves
needed capacity before modifying caller output/free slots, validates and
saves actual binding indices, calls real realloc, retains original
state on allocation failure, rebases all nonnull bindings on success
and only then generates the same ascending texture names. Actual GPU
texture allocations, pixels, source IDs and source GL calls remain
unchanged. No change to reconstructed game source, texture precision
or mip quality. Unrelated invalid/duplicate delete accounting is not
claimed fixed.

Actual native standalone A/B uses the same 16-byte aligned allocator
owner (normalized COFF
ded00f96507d455ddc0e5dec7c0daef0694bc3094fc99fe5fd529827a6d01b12).
Actual map checks all 21 allocator functions and 31 fixture texture
symbols, exact original 18 underlying imports. The original growth
path from 64 slots to144 (85 names) demonstrably moved the table;
all four previously genuine bound IDs became invalid (UINT32_MAX).
The fixture held at check16 before any stale-pointer dereference,
with 64 actual bytes of pre-growth texture readback.

Candidate actual native PASS753, 5 cycles, two actual relocations
(capacity144 and344), all four existing bound IDs1–4 preserved without
rebinding, 368 actual name checks and 448 actual bytes of GPU backing
readback, zero mismatches. Reproduce with
`port/tests/build_xbox_pbgl_metadata_probe.sh NXDK PBGL LLVM_BIN baseline|candidate NEW_OUT`.
The baseline is a deliberate safe hold on genuine obsolete metadata,
not a successful game path; no game data or media input.

Initial64 table requests24,832 bytes instead of99,328. A fresh
first compact64 standalone mode cost1333 pages vs fresh256 mode1365
pages: observed32-page difference; warmed 256/64/256 all cost1334,
reflecting retained allocator pages. Final growth cycle before15801,
closed15753; larger peak heap retention does not establish a live
table leak or guaranteed decommit. The actual normal game reached at
least88 simultaneous names, so a64-step table grows to128, reducing
the theoretical requested saving to49,664 bytes. Normal source memory
benefit must be measured, not extrapolated from fixture.

`port/tools/prepare_xbox_pbgl_metadata_growth.py EXACT_OWNER_C
lifetime|census 64|256 NEW_PATH_OR_DASH` generates the clean private
SDK owner, no fixture selector, counters or extra exports. The normal
game builder opt-in `DUKEMP_XBOX_PBGL_METADATA_STEP=64` or `256`
preserves existing source owner verifiers. Unselected builds remain
unchanged. V48 tests the ordinary clean64 candidate with the previously
verified compact ZIP, staging and app-only stack options, with the
rejected draw-use observer disabled (strict source ticker/reclaim policy
unchanged). Campaign acceptance is still pending.

Actual normal V48: initial named census cap64, requested24,832,
pre/open physical8668/7398 compared with V47 8665/7363: observed
32-page mode cost difference and +3 pre-mode pages (draw diagnostic
removed). Actual later cap128/request49,664 with 56 live names including
default. Genuine renderer activity reached 336 completed logical
uploads and 152 presents; prior strict source LRU freed 53 real cold
owners, final strict cold0. A later distinct 256x256 RGB8 texture27
still required64 pages with only17 available after the stage owner
had returned (resource before2/converted17, GL0x505 before chunks).
Minimum deficit47 pages. Texture residency timing varies; this run
was not first playable and no full campaign memory guarantee. The
clean normal source build with the explicit candidate passed existing
owner-map checks.
