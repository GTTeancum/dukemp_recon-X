# Optional bounded overlap-safe shared copy

The original platform adapter's shared cpu_memcpy calls the pinned
PDCLib memmove, which copies bytes individually in either direction.
This owner is used for ordinary engine copies, including shared
geometry, model and resource buffers. Preserve the overlap-safe
contract; do not replace with an unchecked memcpy or change other
allocator/decoder ownership.

The optional `DUKEMP_XBOX_CPU_COPY_BLOCKS=ON` is Xbox-only,
core-only and default-OFF, scoped to p3shared/cpu_init. It selects
backward order only for a higher overlapping destination using
unsigned address difference, without end-address addition in the
decision. Each complete 16- or 4-byte block snapshots its contents
before any destination write, using constant-length byte-buffer
copies. Tails are exact bytes, with no alignment or alias-cast
assumption, no read outside valid extents, no SIMD or DF flags.
It returns the original destination and handles identical pointers
and zero size as before.

Independent root host OFF/ON O0/O2/Os each passed 45,234,540 checks
across94,852 lawful cases, including all valid small ranges,
shifted overlap, separate exact independent allocations through
1 MiB, full destination/source bytes and return identity. O2
ASan/UBSan both passed the same counts (LeakSanitizer separately
disabled because the environment cannot run its ptrace check).
No volatile or MMIO use is asserted.

Fresh root CMake OFF/ON each had100 compile command rows; the new
definition applied only to cpu_init.cpp. Exact generated source
SHA256 85c8fff9a5b3c2654adc0792ae4e84e4de047000c26e5a01a14457ba0033419c.
Actual target -Os OFF9023B/ON9243B, .text2029→2277 (+248),
same BSS and read-only data. OFF actual game archive code matches
plus three terminal zero padding bytes, all other sections/flags
and symbolic relocation offsets/types/targets match. ON preserves
first2024 bytes of unrelated functions exactly, removes only
old memmove import and its single relocation. Target assembly
uses four 32-bit loads before four stores per complete block, with
bounded scalar remainders, no helper calls/SIMD. No native timing
or normal gameplay performance claim yet.

Host reproduction from port:
```sh
{ printf '#include <stdint.h>\n#include <string.h>\n#include <stdio.h>\n#include <stdlib.h>\n'
  sed -n '/^#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_CPU_COPY_BLOCKS) && DUKEMP_XBOX_CPU_COPY_BLOCKS$/,/^#endif$/p' functions/cpu.cpp
  cat tests/xbox_cpu_copy_smoke.inc
} > /tmp/cpu-copy-smoke.cpp
for on in 0 1; do
  clang++ -std=gnu++98 -O2 -fno-builtin -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_CPU_COPY_BLOCKS=$on /tmp/cpu-copy-smoke.cpp -o /tmp/cpu-copy-smoke
  /tmp/cpu-copy-smoke
done
```

A detached native timing and exact parity fixture is compiled and
linked from the exact guarded copy source extracted twice. The
old named external wrapper imports the actual pinned memmove;
the candidate wrapper imports nothing. Link map verifies separate
owners and one named receipt. No game, audio, files or renderer
are used by this test. Actual XBE SHA256
e035605d578cb0d99fd509e7f5a6fab15f04e2905b9612be2293a207a2e5dfff.
Expected actual stable named receipt version1 size2356 seq2/status1,
48 independent rows (16 lengths through262144, three legal
disjoint/overlap patterns),5,348,754 checks, ABBA timing,
6,900,504 calls and162,004,008 bytes across both arms, actual
kernel QPC frequency and per-row totals. Input snapshot and
return identity verified outside the timed copy loop. Native
execution still pending; no gameplay or production speed claim.

## Actual detached native timing and exact parity PASS

Two byte-identical2356-byte terminal receipts, seq2/status1,
5,348,754 checks/hold0, all48 rows, genuine QPC3,375,000 Hz.
Independent reader recomputed each original size, gap, repetitions,
return-identity call count, full backing verification length and
timing totals. Three legal profiles: disjoint, overlapping gap1,
overlapping gap17; each 16 lengths, paired ABBA. Representative
baseline/candidate ratios across the three profiles:
n1 0.999–1.375x (not universal benefit); n16 2.76–3.92x;
n64 6.49–11.95x; n256 13.85–18.35x;
n4096 6.95–32.06x; n262144 15.67–23.94x.
These are isolated native-emulator shared memcpy/memmove
workload measurements, not ordinary gameplay performance,
physical hardware timing, or measured live size distribution.
Keep optional default OFF. A future isolated ordinary R47 replay
can replace only p3shared member014, retaining original RGB
candidate member071 and all other archive owners exactly.

R51 private isolated ordinary link candidate constructed against exact
R47, not combined with WC, frustum or checkpoint thumbnail. Original
virtual-path -Os compilation and generated OFF replay normalize to
identical raw COFF; only p3shared member014 changed (9027→9247B), all
95 other original archived member bytes/order exact. Existing public
and private identities and all constructors identical; original
memmove remains owned by PDCLib, original shared copy function
identities unchanged. Full static link audit passed. Private candidate
XBE SHA256 1ce7898fbc0b92c52c369f8add4e3c7174bf78c5ca55985569ba5555e97bb680,
ISO 30caf0b10bcced08942452e75b51973460906affbbb40384640b113462ebe40c;
27 original private disc file identities, XBE alone changed. Normal
native gameplay qualification remains pending; no default activation.
