# Optional original renderer immediate scratch commitment

The exact original `r_device_t` reserves a 256000-byte `reg.imm_ptr`
from the system heap in its constructor and frees it in its destructor.
The public `ireg_t` fields and inline `imm_alloc` cursor are unchanged.
Original source has four generated-stream allocations. The current
normal port copy adds one existing color-preparation allocation in
`port_has_source`, immediately used by its original memset. All five
actual generated-copy allocations now check the same bounded owner
before executing their unchanged inline cursor advancement. Original
cursor resets do not clear or decommit prior contents. No stream,
vertex, index, texture, image or shader quality setting changes.

The optional Xbox-only owner reserves the entire same logical capacity
plus one private committed metadata page per renderer. Data commits
in 4 KiB increments only when the exact source request needs it, with
checked count×stride bounds and unchanged stable base address. Existing
bytes persist until original destruction; there is no early decommit,
resize, source state injection or direct render skipping. The owner
accepts only its trusted live constructor-created base. The original
system-heap statistic counts actual CRT allocations, not this separate
VM allocation; the dedicated numeric receipt counts actual reserved
and committed bytes, creates/releases and growths. `max_end` records
the largest endpoint that triggered commitment, not all hot-path
within-page uses. The 256000-byte logical capacity is never reduced.

Detached actual Xemu qualification: exact pinned production allocator
owner all 21 mapped functions; 40 checks, two independent original-size
buffers, 817088 exact byte comparisons, 262144 freshly committed zero
bytes, four invalid bounds checks, stable virtual base, genuine actual
VirtualQuery reserve/commit and original cursor-reset reuse; clean
release for both owners. The prior CRT allocation used 128 physical
pages for two original buffers (16218→16090; CRT retained these arena
pages after free). The same run's two new idle owners used two metadata
pages (16090→16088), then 16087→16082→16024 during actual growth, finally
16090 after both released. These are incremental measured costs, not
proof of a universal retail saving. The 92-byte stable terminal receipt
SHA256 `63048c26ca5dc86ee080bc514b2d8db7a1eec95f74383bdc73fb5e5ff356390b`.
Build `port/tests/xbox_immediate_lazy/build.sh NXDK LLVM_BIN NEW_OUT`.

The current exact target baseline `066_r_device.cpp.obj` normalized
hash reproduced from source. All original definitions and constructor
identities were retained; the only new definitions in that archive
member are three diagnostic string literals and only three new
undefined references to the actual platform owner. The other archive
members and all 29 original platform objects are byte-identical.
Independent linked image checks retain all 12 module records, 198
original ordered constructor relocations, 3111 dynamic API identities
and 13 original writable receipt roots. Exactly one new ordinary
writable/nonexecutable receipt root has the new scratch owner.
The mapped image increases by one 4 KiB page. No source files under
`src/` were modified. `DUKEMP_XBOX_LAZY_IMMEDIATE=ON` is explicit;
without opt-in the existing behavior is unchanged.

## Actual normal run R29

Original normal New Game with the same R27 candidate and only this
scratch owner reached intro avatar653, camera656, HUD665, shadow
particle666 and original story camera UI667. The real story continued
through 507 actual presents. Display startup free pages 9346→8408
compared with R27 9285→8347 (+61 at both matching boundaries). The real
owner reported one reserve, one growth, 8192 total committed bytes
(one metadata and one data page), full 256000 logical bytes,
262144 reserved bytes and growth endpoint264. The exact native 448
free pages were observed at a later story frame, not an initial estimate.
After an ordinary supported Return input the next distinct 512×512
RGBA8 texture storage allocation required 1048576 bytes/256 pages;
49 free before old staging release, 64 after, still GL1285. Duplicate
200-byte fatal records SHA256
`6bb87ec947d0d5dc42fca3b3c5bcef979017b34cf6a79e5d9728efd96c30fde6`.
The latest source log retained intro UI667 only; no first-map transition,
player control, or campaign completion claim from this run.
