# Optional shared 32-bit data fill

Original `v_memset32` is a common renderer color/data fill used by
ordinary vertex color expansion, fallback vertex color and light
initialization. Actual pinned R47's scalar word loop has four
instructions per word. The Xbox-specific optional shared leaf uses
SSE1 MOVSS/SHUFPS exact bit replication (no floating-point arithmetic)
and four unaligned MOVUPS 16-byte stores per full group of16 words;
original scalar tail and zero-length behavior retained. No overread,
no output outside valid int-word storage, no requirement beyond
original four-byte alignment, no altered arithmetic or FP controls.
Negative/out-of-range counts are outside the original lawful API
contract and not executed or extended. No volatile/MMIO claim.

`DUKEMP_XBOX_FILL32_SSE1` defaults OFF, Xbox core-only, requires
p3shared, and enables only the shared vstring TU. Actual root host
O0/O2/Os OFF/ON all six PASS6,033,924 checks,10,592 cases,5,991,524
words and16 zero-null actions. Covers arbitrary 32-bit patterns,
all four word alignment residues, lengths0–128, boundary/large lengths
through65536, random valid lengths, full surrounding guard words and
exact MXCSR/x87 control state. No game data, file or rendering-state
injection.

Actual root full-core CMake OFF/ON each599 compile-command rows;
only the intended vstring source gets the option. The original
generated source5266B is unchanged outside exact function replacement;
new source6151B, SHA256
3f7bc4c70a74049b8ea9ccd6c62c948b329256a0fc97230e3c2deaf02b851de8.
Actual Release COFF5377→5457B with all global definitions/imports
unchanged. Exact actual pinned R47 -Os replay OFF3602B normalized
SHA3c481ac5f64710d6380d6d16b909001a96de87fcec1a86031aa7da7b067df394;
ON3646B normalized c640b354d33d48118e091fa3c0a34b4db17e8691853d01df04c4443300a13e55,
matching independently verified complete target symbol/relocation and
section audit. Native timing and normal gameplay qualification pending.
No real-world FPS gain or default activation claimed.

Host reproduction from port:
```
{ printf '#include <stdint.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\ntypedef char int_width[sizeof(int)==4?1:-1];\n'
  cat functions/fill32.cpp
  printf '\n'
  cat tests/xbox_fill32_smoke.inc
} > /tmp/fill32-smoke.cpp
for o in 0 2 s; do
  for on in 0 1; do
    clang++ -std=gnu++98 -fno-builtin -fno-strict-aliasing -ffp-contract=off -Wall -Wextra -Werror -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_FILL32_SSE1=$on -O$o /tmp/fill32-smoke.cpp -o /tmp/fill32-smoke
    /tmp/fill32-smoke
  done
done
```
