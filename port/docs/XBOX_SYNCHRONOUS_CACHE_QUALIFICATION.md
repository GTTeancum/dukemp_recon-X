# Shared immediate-render cache: synchronous Xbox owner

The original CPU game uses one immediate-render allocation and resets after
`rend_flush_pools`. The existing cross-platform port adapts it to two banks so
an asynchronous renderer can still read the previous bank. In the linked Xbox
GL1 path, real source flush completes CPU staging before reset, modern async
render is not linked, and all four actual native `port_batches` callback
words were zero in normal V20 and hybrid V22. Native logical cache size was
262,144 bytes. The old port owner nevertheless requested twice that size.

An Xbox-only single-bank branch keeps the logical source capacity, 8-byte
alignment, 1.5x growth and actual source data. Physical backing includes the
small tail padding for odd logical capacities. Guards reject invalid extents,
unexpected asynchronous ownership and actual allocation failure rather than
silently proceeding. The non-Xbox branch remains the former two-bank port
implementation. Original `src/` is unchanged. This does not lower detail or
replace render output.

Detached fixture exercises the exact replacement source and real native
allocator, not a simulated GPU. Host O0 and O2 each passed baseline 15 checks,
sync 13 checks, and the three explicit modeled negative cases (unexpected
async, null allocation, null growth) terminated with the expected SIGABRT.
Both native objects link all 21 allocator symbols to the single qualified
16-byte allocator owner. Actual native Xemu 0.8.141 receipt read stable twice;
both modes released every measured page. Native checks include actual usable
size and valid statistics.

| Mode | Initial/growth requests | Actual usable size | Before/initial/growth/released free pages |
|---|---:|---:|---|
| Baseline (two banks), 16 checks | 524288 / 786432 | 528352 / 790496 | 15860 / 15730 / 15666 / 15860 |
| Xbox synchronous (one bank), 14 checks | 262144 / 393216 | 266208 / 397280 | 15859 / 15793 / 15761 / 15859 |

Saving in this isolated real allocation: **64 pages (256 KiB) at initial
capacity, 96 pages (384 KiB) after growth**. All logical allocation and rollover
checks passed, preserving the previous bytes through actual realloc. Actual
full-game behavior and physical savings have not yet been verified with this
candidate. The detached fixture is not a playable-game or campaign test.

Rebuild both private test images using
`port/tests/build_xbox_rend_cache_smoke.sh NXDK LLVM_BIN NEW_OUT`.

## Actual full-game diagnostic V24

Fresh hybrid core compiled all 595 original units; normalized COFF comparison
against V22 changed exactly the single shared cache replacement unit, with
594 identical units. The generated module table stayed byte-identical.
Strict linked audit passed 12 modules, 198 constructor slots, 3111 dynamic API
identities, 10 receipt roots and all exclusive allocator/PBGL/SDL owners.
Actual native normal title menu rendered, logical cache 262144 and all four
async callback words were zero. Same source-pool stable V24 title sample
2255 free pages, V23 2191. Genuine USB Up/Enter then reached intro avatar,
camera and HUD source as V23; last actual display V24 259 free pages vs
V23 195, both with the same actual audio cache 5,453,960 bytes, exactly
64 observed pages more. The guest subsequently reset. No campaign checkpoint
is accepted; this is an actual full-game memory improvement, not a complete
playable result.
