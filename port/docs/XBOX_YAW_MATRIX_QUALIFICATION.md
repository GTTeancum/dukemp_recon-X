# Optional exact pure-yaw matrix arithmetic

Default OFF, host and target-object qualification only. This is a
source-shared port CPU trampoline candidate (`cpu_init.cpp` owner),
not a change to camera, projection, actor behavior or renderer
synchronization. Original all six sine/cosine evaluation decisions
run in their exact original sequence. Only pure yaw with exact
zero pitch/roll bits, exact identity pitch/roll trig coefficients,
finite normal-or-zero yaw coefficients and nearest MXCSR arithmetic
can take the direct original Y matrix. Structural zeros are
canonicalized to reproduce both ordered sparse matrix products.
The complete original sparse multiplication fallback is retained
for every other case, including nondefault rounding.

Original Xbox CPU trampoline code SHA before merged candidate
7590 bytes 85c8fff9a5b3c2654adc0792ae4e84e4de047000c26e5a01a14457ba0033419c;
merged canonical source 9392 bytes
88fb9e4b379862b46e108a7208241d8a93ae5f6bedc9761ce16ae2c12efd44f5.
Independent actual pinned clang20 host strict O0/O2/Os each
PASS 11,322,624 checks / 246,144 cases / 27,008 fast /
219,136 fallback. Exact extracted original arithmetic and trig
bodies, independent x87 and MXCSR rounding combinations, sticky
exception presets, FTZ/DAZ, signed zero, finite normal extremes,
subnormal/nonfinite fallback, s/c coefficient cases and mixed
axes. Compare every matrix bit, guard words, original trig
argument/call order, errno and FP controls/sticky/TOP. Reproduce
with `python -B port/tests/xbox_yaw_matrix/run.py --llvm-dir <pinned LLVM bin>`.
Synthetic arithmetic qualification, not gameplay.

Actual pinned i386 -Os raw named original object 9243 bytes,
timestamp-normalized SHA371b6c23d567a8b2badc239fd70730dd9846d0ed0de23ba0accd59f0b22c9985.
Using the exact same compiler arguments via stdin, original,
macro absent and explicit zero all normalized
e866b529751129ca9cb38d679f7eacac4b2b22cdd467f4ef332eda696e4ed921
(9243 bytes); ON 9587 bytes normalized
ce18eb9cbb91fb2bf99c3f09334097084355435368a1ec3f33d38828442cfa72.
All 111 named symbol identities/types unchanged. Fresh CMake
configuration selects exactly the original cpu_init.cpp translation
unit when enabled; Xbox-core and p3shared guards only. No native
fixture, no normal game link or timing for this change yet.

Current actual A02 sparse render-bucket observations are dominated by
the existing hw_flush interval (~80.6% of sampled bucket time); the
transform phase is only ~0.5%. This separate numerical candidate
cannot be represented as a measurable gameplay acceleration or
estimated 30 FPS improvement. Leave OFF pending gated native timing;
do not pursue this at the expense of ordinary campaign testing.
