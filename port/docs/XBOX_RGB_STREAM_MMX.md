# Optional original four-color stream arithmetic

The existing shared color stream adapter already loads groups of
four 32-bit colors before writing them. The candidate returns the
four add, no-alpha add, scale, and constant scale operations to
bounded register MMX groups, retaining the original port adapter's
load-before-store grouping, exact per-byte arithmetic and scalar
tails. Shifted overlapping arrays within a valid allocation preserve
the earlier adapter grouping; no claim about a wider overlap
contract in the original executable. The two scaled-add wrappers
remain unchanged. All new MMX groups perform EMMS and declare the
x87/MMX clobbers. No output format, shader, texture, table owner,
or source timing changes.

Default-OFF Xbox-only `DUKEMP_XBOX_RGB_STREAM_MMX=ON` scopes to
the existing p3shared rgb_stream source. Root host O0/O2/Os
OFF and ON all passed 14,843,846 assertions per configuration:
independent byte-pair reference in all four lanes, untouched input,
valid in-place/overlap groups, exact one-to-seven color extents,
empty input, constant/null second input and x87 restoration. Root
combined prior packed RGB option at O2 trap-UBSan OFF/ON stream
also passed the same count. The explicit MMX memory widths are
qualified by source/target inspection, not assumed from a sanitizer.

Fresh root CMake OFF/ON each 100 compile rows, only ON rgb_stream
has the new definition. Generated exact SHA256
0314d1ccc52df870c0ea19fd2e2dbf91f034a71cf8f31235a1126e3b58950aa6.
Actual pinned target -Os compiler output OFF6365B/ON2766B, with
.text5030→1236 (-3794), BSS24 unchanged, readonly constants
16→12 bytes. The original game archive has the same OFF code
plus two zero padding bytes; the symbolic relocations and other
section data/flags match. All six public stream functions and six
stream-pointer storage identities are retained; scalar rgb_add
and rgb_scale are already-existing imports, unused memcpy import
removed, compiler-local constants differ. No native FPS or
campaign-parity claim. Keep option OFF until genuine qualification.

Host reproduction from port:
```sh
{ printf '#include <stdint.h>\n#include <stdio.h>\n#include <stdlib.h>\n'
  sed -e 's/unsigned long/uint32_t/g' -e 's/__fastcall//g' functions/rgb_add.cpp functions/rgb_scale.cpp functions/rgb_stream.cpp
  cat tests/xbox_rgb_stream_mmx_smoke.inc
} > /tmp/rgb-stream-smoke.cpp
for on in 0 1; do
  clang++ -std=gnu++98 -O2 -fno-builtin -Iinclude -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_RGB_STREAM_MMX=$on /tmp/rgb-stream-smoke.cpp -o /tmp/rgb-stream-smoke
  /tmp/rgb-stream-smoke
done
```
