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

## Independent 1280 KiB detached trial (21:49 ET)

The same fixed observed source-shaped nested frames were compiled without
altering their sizes, lifetime or touch pattern. The additional 1280 KiB
comparison is selected explicitly:

```sh
port/tests/xbox_stack_smoke/build_ab.sh NEW_OUT 1280
```

Both real console fixture builds verified exact matching PE and XBE stack
extent, the actual kernel thread bounds, writable pages, and the complete
nested frame sentinels. Their duplicate stable 104-byte PASS receipts
were:

- 1536 KiB SHA-256
  `f7afe22efc73882ff0284807269d71ac98220f17f5f0b3dbe123755a6ea808de`.
- 1280 KiB SHA-256
  `ec76c4935b0cd862a0cd8df1add9a25dd2098ec46d7d4cebe862501896304176`.

| Actual fixture | 1536 KiB | 1280 KiB |
|---|---:|---:|
| Exact kernel stack span | 1572864 | 1310720 |
| Actual RW stack pages | 384 | 320 |
| Observed nested depth | 545444 | 545444 |
| Untouched lower margin | 1027420 | 765276 |
| Thread ID (both samples) | 28 | 28 |

The stack occupies exactly **64 fewer physical RW pages**. The whole-machine
available page samples were 15549 and 15915, respectively; other startup
allocations differ between runs, so their entire difference is not attributed
to stack reduction. Both retained greater than twice the sampled nested depth
and passed bounds/sentinel checks. This is not an exhaustive campaign stack
safety proof.

`DUKEMP_XBOX_PRIMARY_STACK_1280_DIAG=1` is an explicit separate test entry
guard, paired with `-stack:1310720` and actual PE/XBE verification.
The published normal 2 MiB stack and prior 1536 KiB diagnostic behavior are
unchanged. The 1280 KiB candidate is a normal-source native diagnostic only,
not a new production sizing default. No game data or fixture binaries are
included.

## Independent 1152 KiB detached trial (22:20 ET)

```sh
port/tests/xbox_stack_smoke/build_ab.sh NEW_OUT 1152
```

Real native 1280/1152 KiB comparison retained the identical nested frames
and independent physical stack page/protection checks. Duplicate 104-byte
terminal receipts SHA-256 4010ec4ac1988b97cdf9984d4f371aa85fa77a6aa59bfa3bb68cbadd611d24d2
(1280) and 7c7fff36290cb92e427d55b9843346f82d320819484ee46f07822113134095ca
(1152).

Both PASS, actual stack spans 1310720 and 1179648, writable pages 320 and
288, same genuine observed depth545444 and thread28. Actual lower margin
765276 to634204 bytes, still more than twice observed depth in both.
Candidate exactly 32 smaller RW stack pages. Whole-machine free pages
15613 and15947 reflect differing guest startup, not solely stack pages.
The explicit DUKEMP_XBOX_PRIMARY_STACK_1152_DIAG entry define and
-stack:1179648 pair are a separate measured-shape diagnostic only,
not a validated campaign sizing default. Normal 2MiB requirement intact.
