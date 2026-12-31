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

## Actual source callback qualification prepared

After the detached numeric test passed, four separate pinned target
application fixtures were built: CPU callback arms OFF and ON and
analog HDTV device arms OFF and ON. The generator accepts only the
exact current generated128 KiB application owner and the exact
previous mature synthetic fixture includes. It does not relax any
older source pin or change normal production configuration.

Actual CPU generated source e6ba6cd3b17cd3aece1a52369985fd55080cb5359deef40849e958f0e50baec8
is identical in both arms. Device source
9e962eebde48fadc6f55fb94a41d71786f9af3db7a20a757e216e23203ac1873
also identical in both. Link map verified all21 allocator and9 direct
SDL atomic functions in each fixture and all30 generated SDL audio
functions, six original clean HAL audio symbols and exact SDL
device-driver metadata owner in both HDTV builds. Exact existing
restored decoder archive retained; no decoder/asset behavior changes.

Run CPU OFF first, require complete original callback numerical and
stack proof, then CPU ON. Named duke_mixer_stack_probe receipt192B:
v1, seq2/status1, checks5/hold0, selector21/0, two genuine
256/128 KiB worker lifetimes. Per row1345 checks,40 callbacks,
40960 frames,81920 exactly compared values,40 publish posts and
entered/returned,64/32 owned physical pages freed on join. Observe
matching mix thread terminal receipt. This is actual source callback
numeric proof with no device opened.

Only if both CPU arms pass, run the serial HDTV OFF and ON fixtures.
Require the two original actual callback lifetimes in the named
duke_app_mix_sustain260B receipt (phase4/hold0, actual 48000/S16/stereo,
1024 frames and4096 bytes per callback, elapsed>=3000ms, >=120 callbacks
per cycle, entered=returned, frames and posts/drain conserved, actual
128 KiB stack and at least64 KiB remaining, genuine pause/close/quit).
The existing SDL device128B and mix thread receipts must independently
confirm exact posts/waits and real HAL/driver open/close ownership.
This would qualify emulated analog lifecycle, not a physical DAC
waveform or audible game content. All four XBE/ISO artifacts are private
builds only; no native execution yet and no production opt-in wiring.

The actual native CPU callback OFF and ON fixtures have now run
serially. Both original application callback arms independently
passed two identical192-byte terminal reads (seq2/status1,
checks5,hold0,selector21/0) and matching two identical128-byte mix
thread terminal reads. Each has two actual worker stack rows,
256/128 KiB, checks1345 per row, 40 entered/returned callback
calls, 40960 frames, 81920 exact S16 comparisons, 40 publish
posts, genuine 64/32 physical pages restored after join. Terminal
mix phase7, 80 entered/returned, 160 block starts/returns,
81920 frames, 80 publish posts. Initial OFF host-reader validity
was false solely due to an incorrect expected magic word for
the existing mix receipt; independent source-derived verification
of both unmodified stable native receipts and all other fields
passed. ON used the exact original mix magic and passed directly.
No sound device was opened by either fixture. Actual analog HDTV
device OFF/ON lifecycle tests are next, still no audible waveform
or physical hardware claim.

## Native actual analog application device lifecycle PASS, both arms

After the CPU callback PASS, the detached original source application
opened the real Xbox SDL2 device with actual HDTV AV pack adapter4
using its pinned analog-only HAL (digital output remains disabled).
Both OFF and ON ran serially with synthetic nonmusical pulses only.
Each produced two actual device lifetimes, two identical260-byte
terminal reads plus independently stable128-byte SDL driver and
128-byte original mix receipts. Actual application and driver results:

- OFF: sequence588/status1, two cycles3016/3018 guest ms with
  227/262 callbacks entered=returned=publish posts=sem drains,
  232448/268288 frames. Total489 callbacks, 978/978 blocks,
  500736 frames; driver 491 successful HAL callback posts,
  489 successful waits/gets/plays, no errors.
- ON: sequence584/status1, two cycles3010/3004 guest ms with
  285/287 callbacks entered=returned=publish posts=sem drains,
  291840/293888 frames. Total572 callbacks, 1144/1144 blocks,
  585728 frames; driver576 successful HAL callback posts,
  574 successful waits/gets/plays, no errors.
- Both actual source 48000/S16/stereo/1024 frames and4096 bytes;
  stack131072 with minimum observed margin125812/125848 bytes
  respectively, both lifetimes before15640/live15606/after15640
  physical pages. Both exact two device open/close/quit cycles,
  four real SDL buffers allocated/released, two prequeued buffers,
  two semaphores created/destroyed. No post/wait/allocate failures.

Initial private host validators incorrectly equated prequeued
buffers to all allocated buffers, and all SDL driver cycles to
unpadded application callbacks. Independent source-derived
verification on the untouched repeated guest receipts corrected
these assumptions: SDL allocates two buffers per open, prequeues
only the second and can queue silence while paused without
invoking the application callback. Both driver wait/play/get
counts match each other and HAL completion posts equal completed
driver waits plus the two prequeues. The actual application
status was PASS on both original arms; no modified test retry was
used. This verifies actual guest analog device lifecycle and
application callback progression, not physical DAC audibility,
game music or a controlled whole-game speed comparison. The
normal production opt-in remains OFF.
