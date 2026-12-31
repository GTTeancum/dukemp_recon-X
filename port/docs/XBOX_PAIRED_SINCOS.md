# Optional original paired x87 trigonometry

The original shared `src/p3shared/vmath.cpp` implementation used one
x87 paired FSINCOS instruction. The port's existing leaf uses separate
sin/cos functions. `DUKEMP_XBOX_PAIRED_SINCOS=ON` is an Xbox-only,
default-OFF experiment scoped to the existing p3shared translation
unit. It uses the original paired instruction and store order for
signed zero and normal finite binary64 inputs of magnitude at most
2π, and retains the existing separate fallback for every other bit
pattern. No game state, animation timing or source data change.

Detached host test O0/O2/Os each PASS84,324 checks (21,081 finite
inputs) against the original independent x87 output constraints,
including exact signed-zero and range edges, original fallback
samples, paired alias output store order, and unchanged current x87
stack top/control word. Pinned i386 NXDK fixture compiles at all
three optimizations. No exceptional FPU-state parity claim.

Actual pinned independent full vmath source compile preserved 133
public definition/import identities; explicit OFF exact original
25 section contents and relocations, ON only the intended paired
branch plus unchanged fallback. Fresh root CMake OFF/ON configuration
with identical100 compile-command rows shows opt-in define on exactly
`src/p3shared/vmath.cpp` only. No normal game activation or native
performance measurement yet. Original source tree unchanged.
