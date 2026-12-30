# Primary stack isolated sizing A/B

Detached source-shaped nested frames (348,508 + 195,968 bytes)
are unchanged from the existing primary stack qualification. Both
actual native A/B builds verify the exact XBE/PE stack reservation,
actual kernel bounds, RW stack pages, own thread ID, descending
nonoverlapping frames, every touched page sentinel and greater than
2× the observed nested depth. No actual normal source stack tuning.

| Actual fixture | 2 MiB | 1.5 MiB |
|---|---:|---:|
| Actual kernel stack span | 2,097,152 | 1,572,864 |
| Actual RW stack pages | 512 | 384 |
| Actual observed nested depth | 545,444 | 545,444 |
| Untouched lower margin | 1,551,708 | 1,027,420 |
| Available physical pages before/after | 15,365 / 15,365 | 15,492 / 15,492 |

Both PASS with exact source-shaped depth and same own thread ID28.
Stack ownership differs by 128 actual pages; overall physical
difference in these native fixtures 127 pages. These are detached
tests of the observed nested frame shape, not a proof of every
normal game call chain or future campaign stack depth. The normal
2 MiB source reservation is unchanged.

Reproduce with `port/tests/xbox_stack_smoke/build_ab.sh NEW_OUT`
with pinned NXDK_DIR and LLVM_BIN. Actual named receipt 26 words,
version2, 104 bytes, genuine stable completion. No original assets.

## Ordinary native diagnostic candidate (10:26 ET)

V53-r2 genuinely failed a later persistent 64×256 texture allocation
with 16 pages needed and 14 physically available at the storage
operation. The earlier V53-r1 avatar transition proof remains separate.
V54 is an explicit diagnostic using `-stack:1572864` and
`-DDUKEMP_XBOX_PRIMARY_STACK_1536_DIAG=1` together for the entry
translation unit. The normal original 2 MiB requirement and guard
remain the default; the diagnostic still requires the real kernel
stack bounds, an in-range local probe, and at least 1536 KiB. All
original engine archive and platform inputs were unchanged except
that single entry object. PE reserve and XBE stack extent both verified
1572864; original V53 was2097152.

Actual native V54 entry span1572864 with kernel-reported in-range
local probe, free14130 pages (V53-r1 comparable free14001, +129).
Native initial display opening before/after8907/7637 versus V53
8778/7508 (+129 at both observed boundaries), same mode cost1270.
Stack ownership itself is128 pages smaller; available-page difference
varies with other actual allocations. The full ordinary game and
campaign-wide maximum stack depth are not yet qualified. The latest
V54 ordinary run is active; no lower-quality rendering or reduced
original game pool is used.
