# Detached SSE1/MMX output packing experiment

Existing native analog mixer diagnostics measured 31,275 callbacks
and 62,550 internal blocks in an ordinary R45 campaign run, totaling
64,051,200 scalar float-to-S16 conversions. The shared mixer already
clamps each float using the existing SDL comparison order. The
candidate converts four already-clamped finite values at a time with
Pentium III SSE1/MMX multiply, truncation and saturation, leaves scalar
tails exact and performs EMMS before returning. No SSE2, audio content
or decoder change, playback/device behavior, quality reduction or
digital output support is involved.

Independent host O0/O2 trap-UBSan passed 2,786 cases, 1,903,843 exact
S16 values, 1,038,173 guards, 2,786 x87 checks, source immutability and
an independent binary32/integer oracle. Actual pinned target O0/O2
compilation succeeded. The optional generator accepts the two exact
current app mixer source owners (normal and existing reduced-stack
variant); root verified both generated candidate hashes. It does not
modify the normal build or relax earlier source pins.

A detached native numeric parity/timing test links from pinned NXDK
with no audio device, media or renderer. XBE SHA256
fa76b9a9d1af26b3385e8fe92be9182e09ff93d0e6745ee8b7915ca056b3ed90,
map names both scalar and packed kernels and the fixed receipt.
Expected terminal receipt version1, 144 bytes, seq2, status1,
4,854,374 checks, two profiles, 2,048 calls and 2,097,152 values
per arm per profile, 4,096 final verified values per profile.
Measure the actual kernel counter frequency/totals for ABBA order.
Native execution and source application callback verification are
still pending. No speed claim on Xbox; no normal game activation.
Do not confuse numeric conversion parity with audible analog output.

Actual detached native execution subsequently returned two identical
144-byte terminal receipts: seq2/status1, 4,854,374 checks, hold0,
all expected 2,786 cases/1,903,843 values/1,038,173 guards/2,786
x87 checks, both profiles complete. Genuine kernel frequency 3,375,000
Hz. The same ABBA counts per arm converted2,097,152 synthetic values.
Profile0 scalar365651 ticks (108.34ms), packed331413 (98.20ms);
profile1 scalar313528 (92.90ms), packed200354 (59.36ms).
These are one emulator CPU experiment, not a full mixer, physical
Xbox, audible output or frame-time measurement. Normal build remains
unchanged; actual callback/device qualification is still required.
