# Optional original packed RGB arithmetic

The original shared byte arithmetic is implemented by PADDUSB,
PSUBUSB and packed 16-bit multiply/shift. The port's existing fallback
uses scalar per-byte arithmetic. The Xbox-only default-OFF
`DUKEMP_XBOX_PACKED_RGB_MMX=ON` option restores original lower four-byte
operations in the existing p3shared/rgb translation unit. No 64-bit
read from a 32-bit argument is introduced; operands enter MMX registers
with MOVD. No cross-byte carry, output format, data owner, or table ABI
changes. Every MMX path explicitly performs EMMS, and declares the
x87/MMX clobbers; zero fast paths and all OFF/other-platform behavior
remain unchanged.

Root synthetic O0/O2/Os OFF and ON runs each passed 1,966,296 checks:
every byte pair in each of four lanes with independent mixed other
bytes, 65,536 random word pairs and 36 zero/extreme combinations, exact
scalar reference, ordinary x87 computation after each operation, and
unchanged x87 control word. On LP64 host the fixture alone substitutes
uint32_t for the target unsigned long ABI.

Actual pinned target source generation is identical in OFF/ON
(SHA256 399dfe7a473ba54c03b9542fcbf6d4740b02530320334c4d66bacc4456a271a7).
Fresh separate CMake configurations contained 100 compile commands
each; the optional definition appears on exactly the rgb unit.
Actual target -Os output OFF 2812 bytes, ON2679; .text1404 to1271,
BSS196608 unchanged. All 19 exported/imported identities match.
OFF code, all section sizes/flags/data and symbolic relocation
offsets/types/targets match the actual original game archive member;
the archive's symbol-table indices differ from raw compiler objects.
No new native speed or visual parity claim; production remains OFF.

To run the host comparison from the port directory:
```sh
{ printf '#include <stdint.h>\n#include <stdio.h>\n'
  sed 's/unsigned long/uint32_t/g' functions/rgb_add.cpp functions/rgb_sub.cpp functions/rgb_scale.cpp
  cat tests/xbox_rgb_mmx_smoke.inc
} > /tmp/rgb-mmx-smoke.cpp
for on in 0 1; do
  c++ -std=gnu++98 -O2 -fno-builtin -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_PACKED_RGB_MMX=$on /tmp/rgb-mmx-smoke.cpp -o /tmp/rgb-mmx-smoke
  /tmp/rgb-mmx-smoke
done
```
