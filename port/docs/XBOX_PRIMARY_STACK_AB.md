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
