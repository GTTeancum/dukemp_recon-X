# Optional packed index-span reduction

The native compatibility path already performs an unsigned 16-bit
min/max scan to establish the exact index span and the corrected
array-range owner performs its own required validation. Both calls,
bounds, index order, range rebase and source reads must remain intact.
Long legal spans can reduce four indices at once on Pentium III
using SSE1/MMX signed min/max with an unsigned bias, exact scalar
tails and EMMS. The original small-span scalar loop and every
default-OFF path are retained. No extra bytes are read and no
output is written on rejection. This is independent of the held
renderer visual-parity and source-state lanes.

Root pinned host trap-UBSan O0/O2, OFF and ON separately, each
passed 8,001 spans, 47,982,112 exact words, 96,248,216 immutable
backing bytes, 8,001 x87 checks and 6 OFF/15 ON rejected input cases.
The exact existing valid layout, alignments, signed-boundary values,
overlap with output, tail widths and guard bytes were exercised.
Assembly access widths were inspected in addition to C++ tests.

Independent pinned full owner compile comparison confirmed unchanged
OFF generated array-range C and compatibility C++ objects. Optional
ON preserves API definitions/imports; existing explicit C owner
compiles without O2 and compat C++ O2. Actual game distribution of
eligible index counts has not been measured. Do not claim an overall
renderer speedup based on number of indexed draw calls alone.

Detached native source and builder compare both exact compile
settings (C O0 and C++ O2) with scalar/packed wrappers, same
synthetic input in alternating ABBA order, no renderer/game/media.
Actual pinned root link confirmed all four explicit owners and
named receipt; XBE SHA256
65b968f8f0315aba77d0cae5e42da999867977b80ed7a3055aea71f029806a5a.
Expected terminal receipt version1, 1844 bytes, seq2/status1,
1058 checks, 32 rows of two input profiles and 16 sizes,
kernel QPC frequency and four owner timings per row.
Native timing remains unrun. Normal build has no new opt-in
wiring; current header guard is OFF unless explicitly enabled.
Retain both independent validations in any future integration.

Actual detached native run completed: two identical1844-byte
terminal reads, seq2/status1, checks1058/hold0, all32 rows,
actual QPC3,375,000Hz. Both original language/optimization
owners preserved, each exact ordered/random synthetic scan checked.

Representative actual C O0 scalar→packed and C++ O2 scalar→packed
aggregate milliseconds: random n32,64.08→9.56 and4.82→5.36;
n64,38.05→4.24 and4.83→5.54; n1024,69.92→4.01 and4.19→3.87.
Ordered n32,61.24→12.25 and6.80→7.06; n1024,48.48→2.14
and4.19→3.63. Thus C O0 benefits substantially in these workloads,
but small eligible C++ O2 sizes can regress. Do not enable both
owners unconditionally: first measure actual legal workload ranges,
then qualify the relevant owner independently and retain both
validations. No overall renderer/game performance, real hardware,
or production activation claim.
