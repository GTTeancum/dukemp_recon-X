# Xbox audio ownership: analog stereo only

The game keeps the existing shared mixer, existing SDK SDL2 device and
normal original audio path. No synthesized playback, substitute media,
completion or callback is enabled.

## Actual platform evidence

V18 normal source main menu independently observed the optional SDK
playback-thread receipt: actual SDL device2, thread96 on its own verified
2 MiB stack, first loop entered, actual paused startup buffer received,
PlayDevice called and returned, WaitDevice called but not returned.
There were zero app mixer callback entries/returns. The decoder separately
worked; its metadata cache split was valid and accounted exactly 2,579,670
referenced decoded bytes, 15 referenced sounds, zero decoded-only/eligible
unreferenced bytes, private ring131,072 and encoded copy2,851,030.
The earlier direct official SDL2-only and direct HAL-only no-media probes
also failed to sustain actual callback/consumption. This is not an actual
sound output claim; actual device initialization is proven.

## Exact pinned driver contract

The pinned NXDK SDL2 `src/audio/xbox/SDL_xboxaudio.c` owns the standard
Xbox audio driver. It forces signed16 stereo 48kHz with 1024-sample-frame
blocks; `BUFFER_COUNT=2`. Open creates the real SDL semaphore initially
zero; initializes XAudio; allocates both real contiguous buffers; submits
only buffer1 with the driver's ordinary paused startup contents; and
starts genuine XAudio playback. Actual generic SDL playback loop obtains
buffer0, processes the actual paused branch, calls PlayDevice, then
WaitDevice. The latter is `SDL_SemWait(playsem)`; only the driver's real
DPC callback posts this semaphore. `PlayDevice` return means the buffer
was submitted, not that hardware consumed it.

The pinned public NXDK `lib/hal/audio.c` maintains genuine outstanding
analog/digital buffer counts. Its actual ISR acknowledges completed
analog/digital descriptors and only schedules a DPC when the matching
consumption rule has been satisfied; DPC invokes the registered callback.
The public HAL header explicitly prefers SDL2 for apps. No other genuine
output implementation is available through this pinned SDL Xbox driver.
Artificial semaphore posts, timers standing in for consumption, fabricated
IRQ/descriptor completion or forced mixer invocation would violate the
actual buffer lifetime and are not valid fixes. Keep the real source path intact. The port must account for its actual
device initialization, paused-first-buffer ordering, callback ownership and
real consumption. The observed wait alone does not identify the cause.

## External context, not attribution

The official Xemu issue [#1529](https://github.com/xemu-project/xemu/issues/1529)
reports an NXDK XAudio sample that runs on actual Xbox but stalls in Xemu.
A Nov 25, 2026 report on Xemu0.8.139 says the AC97 buffer-completion
interrupt does not fire and callback-driven playback stays stopped; an
experiment using real descriptor progress still produced no sound, while
ordinary APU emulation worked. Xemu maintainer mborgerson acknowledged the
known issue and planned future work. This describes another report, not the cause of this port's failure.
The port owns its own correctness. Investigate and qualify the exact real
device lifecycle and native callback/consumption using synthetic no-media
fixtures; do not treat an emulator issue as an excuse or assume a fix
requires physical-console access. A physical test may corroborate the
result but does not replace port-side verification. The explicit original
`-nosound` run remains a separately labeled gameplay diagnostic only.

Actual V18-R2 normal original New Game: true SDK playback receipt
ID96 phase13 WaitDevice, one real paused buffer, one PlayDevice
start/return, one WaitDevice start/zero return, zero actual app
callbacks. Actual decoder ID104 phase22 (lock return, argument1)
at held source story UI, 280 work starts/279 returns, 268 decode
starts/268 returns. Valid cache split 4,554,324 bytes, all 18
referenced encoded sounds, zero eligible/decoded-only; 3,598,445
encoded-copy bytes, zero private ring bytes. Largest reference
1,927,164 bytes. Last actual frame1110 and available54 physical
pages. Native kernel hold was on verified decoder stack; exact
faulting instruction not captured because fewer than 4096 stack
bytes remained above ESP, so attribution beyond source phase is
not established. No actual hardware audio acceptance claimed.

## V23/V24 findings

The actual SDK playback thread now reports 512 KiB after a specifically
qualified app callback-only stack change. The separate decoder remains
256 KiB and primary stack 2 MiB. Actual V24 uses the independently verified
synchronous renderer cache; compared with V23's last intro display receipt,
V24 held 64 additional physical pages at the same 5,453,960 bytes referenced
audio cache and same source HUD stage. Both runs reset before a playable level
and neither demonstrates audible output or real completed playback. The
startup wait is a concrete port integration investigation, not an attributed
root cause.

## Actual, isolated device-lifecycle evidence (07:23 ET)

Rebuild the independent fixture with
`port/tests/build_xbox_audio_device_trace.sh NXDK LLVM_BIN NEW_OUT`.
It reuses the existing synthetic nonmusical scalar app probe unchanged.
The generated test-only copies pin the exact public HAL and SDL Xbox sources
and count only existing source outcomes, without additional hardware access,
sample inspection or artificial callback/IRQ/semaphore signals. Link
verification retains the six original HAL code/data symbols and the SDL
driver bootstrap in their respective exclusive generated owners. The SDK
and game source checkouts remain unchanged.

Actual native Xemu trace, stable same-run owner receipt reads while the guest
was stopped after the genuine test hold: actual SDK open succeeded (48kHz,
S16LE, stereo, 1024 frames), app callback called **once** (4096 bytes) then
held after 3013 ms. The first missing lifecycle boundary is now localized:

- HAL initialization and interrupt connection both returned successfully,
  one real Play, two real submitted buffers / 8192 bytes.
- Two actual ISR calls, two analog IOC events and two analog consumption
  decrements. Actual analog outstanding count zero.
- Two digital nonzero status observations but **zero digital IOC events or
  consumption decrements**. Actual digital outstanding count remained two.
- Real shared completion gate never became true: zero DPC queue attempts,
  DPC entries, driver callback, actual semaphore post or WaitDevice return.
- Real SDK two allocated buffers, one prequeued, one ordinary loop submit,
  one WaitDevice entered, zero returns.

Therefore the pinned HAL's dual-output buffer-consumption ownership rule
cannot release a buffer in this run. This is a concrete port/driver lifecycle
boundary, not an attribution to the emulator. The next fix must prove the
configured output path and genuine ownership: if an output is not used,
it must not own submitted buffers; otherwise restore its genuine device
completion. Do not pretend digital consumed or manufacture a completion
signal. No physical playback, normal game or campaign acceptance claimed.

## Standard AV analog ownership (actual standalone PASS, 07:29 ET)

The exact standalone source test is
`port/tests/build_xbox_standard_av_probe.sh NXDK LLVM_BIN NEW_OUT`.
The fixture reads the actual SDK AV adapter configuration and opens only for
the official standard AV adapter code 1 (analog stereo). It records the saved
audio setting separately; that value does not select or prove a digital
endpoint. The test HAL leaves the ordinary digital reset/pause intact, does
not give the inactive digital path any descriptor base, start or submitted
buffer and does **not** fabricate digital consumption or semaphore posts.
All other adapter modes retain the original dual-output HAL behavior.

Actual default HDTV test correctly rejected at adapter4, no SDL open and no
HAL start. Actual separate private composite test configuration, supported by
the official Xemu v0.8.141 config specification, produced SDK adapter1.
Stable native receipts, actual PASS:

- App 3 genuine callbacks and 12,288 bytes, same deterministic 128-sample
  scalar impulse, actual close returned in a test with 21 ms progress.
- Actual 4 analog submissions / 4 IOC observations / 4 consumption decrements,
  digital starts/submissions/consumptions all zero; no outstanding digital
  buffer.
- Actual shared complete4, DPC queue/entry/callback each4, SDK actual
  semaphore post4 and WaitDevice enter/return3, two source-owned SDK buffers
  freed and semaphore destroyed.
- Real HAL open and close performed two init/connect attempts, one successful
  connection and one failure to reconnect on the close reset. Close returned,
  but repeated open/close needs independent verification.

This is a real device-lifecycle qualification for standard AV, not an
audible/physical-console output claim. It fixes the first held ownership
boundary for that actual route without bypassing real buffer consumption.
Digital/other AV routes are still unqualified, and the game must be
tested with its real source mixer, input and level progression. No new
production HAL owner is enabled by this fixture.

## Full-game V27 and sustained callback investigation

The same standard AV route was linked as a private diagnostic to the actual
normal game with V24's same core. Actual title and New Game input reached the
original intro avatar/camera/HUD. The app mixer recorded 102 genuine callback
entries and returns / 104,448 processed frames. Then the actual HAL recorded
104 submissions, 104 ordinary IOC observations, 103 genuine consumption
decrements and 103 real matched retirement gates, but 102 successful DPC
queues/entries/callbacks. One matching completion credit was lost when the
queue coalesced. Actual SDK WaitDevice entered 103 times and returned 102;
digital ownership stayed zero. Later the full game reinitialized at the
prior HUD frontier, 258 actual available pages and the same 5,453,960 bytes
referenced audio cache. The exact source cause of the reset is not established.

Sustained synthetic actual device test demanded >=120 callbacks and
>=3000 ms before real close, then another real reopen/close. Baseline held
after 8014 ms with 64 app callbacks; actual HAL 65 submissions, 64 IOC
observations but only 63 genuine consumption matches, all 63 DPC deliveries.
A separate credit-conservation fixture held after 8020 ms/84 app callbacks:
83 real matched credits, 83 claimed, 83 delivered and zero discarded/pending.
Thus queue-credit accounting does not itself fix suppressed new retirement.

Actual named descriptor/status source observation captured the cause of the
remaining suppression. After actual old terminal consumption, the source
latched drained. Actual new descriptor submissions advanced the native LVI
while the old latch remained set. A subsequent active IOC with current
advanced to the next owned descriptor, and a later terminal IOC for a
different real newly submitted descriptor, were both suppressed by that
stale state. The source trace also observed a real ISR interleaved between
submission before/after records. These are actual ordinary audio owner
observations, not raw IRQs counted as free buffers. A new candidate must
qualify real FIFO retirement, actual publication synchronization, real
completion credits and the complete reopen cycle; no fake callback or
digital completion is permitted.

## Native sustained standard-route PASS (07:41 ET)

Use `port/tests/build_xbox_standard_av_sustain_probe.sh NXDK LLVM_BIN NEW_OUT
baseline|credit|descriptor|ring` with private fresh standard-composite
hardware setup. Source-only fixture variants and actual stable named
receipts reproduce the hold and the qualifying correction separately.
No game files or music required. Other AV packs remain outside this test.

The test-only ring candidate retires genuine published source owner slots
in order based on the actual observed active/terminal descriptor progress.
Publication is synchronized with the one real connected ISR owner, and
consumed-buffer credits are preserved across DPC coalescing. Destructive
source reset cancels only pending old ownership, never invents consumption or
posts it to a new owner. Digital engine is genuinely inactive on standard AV.

Actual two-cycle fixture PASS: 231 and 233 real app callbacks / 946,176 and
954,368 bytes, both over 3,019 guest ms, exact scalar test sample checks,
genuine pause, close, subsystem quit, reopen and second close. Actual HAL
4 source resets, 1 real successful interrupt connection, 3 connection reuses
and no failure. Real 467 analog owner submissions and 467 retirements,
467 synchronized returns / zero failures, ring faults zero, cancelled zero,
credit claimed=delivered=467 / pending0 / discarded0, actual DPC entries
464 and max genuine credit batch2. Digital started/submitted/consumed all
zero. Actual SDK posts467 and completed waits465, four allocated buffers
genuinely freed across two device cycles. Last 128 descriptor rows sequence
1275–1402 contiguous, all 42 complete submission pairs B/after without
interleaving; real terminal row1356 retired two actual owners in sequence.

This is actual sustained native callback and lifetime ownership proof, not
an assertion about analog sound audibility/pitch, real-world physical Xbox
or other output adapters. Full game qualification and a clean production
owner without diagnostic traces are separate. No quality or media changes.

## Clean normal HAL owner (actual native qualification 07:48 ET)

The clean, non-instrumented pinned HAL source generator
`port/tools/prepare_xbox_hal_audio.py` preserves the six original public
HAL symbols and is explicitly linked as a single owner in the target build.
The original standard AV selection and verified ordinary descriptor
retirement, synchronization, genuine completion credits and connected ISR
lifetime remain. No test metadata or test app code enters normal game links.
At this historical checkpoint, other AV packs retained dual-output operation.
The later explicit analog-only scope below supersedes that policy.

Independent actual clean native sustained fixture with exact original
app callback/SDL driver semantics passed both real standard AV cycles:
191 callbacks / 782,336 bytes in 3,011 guest ms and 205 callbacks /
839,680 bytes in 3,016 guest ms; actual pause, close, subsystem quit and
reopen verified, exact scalar checks, no bad callback size. Actual SDL
driver posted 399 times, 397 completed waits, four real buffers released
and two semaphores destroyed. This confirms removing HAL diagnostic metadata
did not regress the verified real callback/close progression. No physical
audio output or exact rate claim.

Actual V29 full game diagnostic with the verified ring trace owner reached a
real normal title, sustained thousands of real game mixer callbacks and
existing source cache eligibility/reclamation, then genuine normal intro
past the prior HUD reset. Real 3D story rendered (Press Any Key), genuine
USB Return issued, then original TV intro script UI command at serial568.
The guest reinitialized before the first playable level. Low physical and
internal pool budgets remain a separate game port problem; no audio
completion failure attributed to that reset without evidence.

## User-directed analog-only scope (08:00 ET)

The clean production generator now selects analog stereo for every AV pack.
Digital remains reset/paused; it has no active descriptor ownership, starts,
submissions, or fabricated completion. There is no cable selection query in
the generated HAL object. The ordinary real analog descriptor publication,
retirement, DPC credits and SDL waits are unchanged.

Actual native default HDTV-profile fixture (SDK AV adapter 4), linked against
the clean analog-only HAL, passed two genuine open/play/pause/close/subsystem
quit cycles: 383 callbacks / 1,568,768 bytes in 3,014 guest ms; 292 callbacks /
1,196,032 bytes in 3,006 guest ms. The genuine SDL driver recorded 679 posts,
677 completed waits, four buffer releases and two semaphore destructions.
No incorrect scalar callback, fabricated device completion or output-route
fallback. This qualifies ownership and callback progression under that
configuration, not analog audibility, physical-console audio or exact sample
rate. Digital output is deliberately unsupported. The earlier composite
test qualified the historical clean standard-route owner; the separate
repeat with this exact all-pack generator is documented below.

The normal game's later reset is traced to an explicit GL1 compatibility
adapter abort on the main thread, after 282 completed texture uploads.
The exact reason is still under investigation; no audio or emulator
attribution is established. First playable level and campaign unverified.


## Actual native composite repeat and reproducible fixtures (08:08 ET)

The exact same clean production analog-only HAL object was linked into the
independent composite fixture (actual SDK adapter1). The two genuine
cycles passed: 280 callbacks / 1,146,880 bytes in 3,020 guest ms; 195
callbacks / 798,720 bytes in 3,012 guest ms. Actual SDL posts478, completed
waits476, four released buffers, two destroyed semaphores, no bad app
callback, both actual pause/close/quit. Together with HDTV this qualifies
real callback and lifecycle ownership on the two tested native AV profiles;
digital output is deliberately unsupported. No acoustic, pitch, hardware
console or precise sample-rate claim.

Rebuild either independent fixture using the production generator:

```sh
port/tests/build_xbox_analog_only_sustain.sh NXDK LLVM_BIN composite NEW_OUT
port/tests/build_xbox_analog_only_sustain.sh NXDK LLVM_BIN hdtv NEW_OUT
```

Both fixture configurations compiled and linked with exact exclusive HAL
and SDK SDL driver owners; the clean generated HAL SHA256 for both is
`b0cbc5df7f6fe1628f98dda04429f630802e5c09891d028b8469f7b93d9659d9`.
The actual cable gate uses the source SDK adapter, not a fabricated setting.
The fixture requires both real 3,000+ ms cycles, at least 120 app callbacks
each, exact scalar size, pause, close and subsystem quit. No game data or
music is required. The parametrized reproducible build is link-qualified;
actual native results above used its equivalent individually gated fixture
sources. The remaining normal game blocker is separately documented as
the shared renderer's temporary texture conversion allocation failure.

## Independently scoped app playback stack candidate (08:45 ET)

The exact existing app mixer was tested on real explicitly created
512 KiB and 256 KiB workers, using the same synthetic nonmusical scalar
fixture, not actual game audio. Both actual native workers completed
1,345 checks, 40 real callbacks / 40,960 frames / 81,920 scalar
comparisons. The actual stack bounds matched requested sizes, with
sampled local marker 5,276 bytes below the top in both (the candidate
sampled margin was 256,868 bytes). All 21 existing selector controls
passed for the unchanged production selector. Actual physical pages
15580 ->15452 ->15580 on the 512 KiB worker, and
15580 ->15516 ->15580 on the 256 KiB worker: exactly 64 fewer live
stack pages in this isolated test. The candidate is not yet production;
independent actual analog-only SDL device open/play/close/reopen with
the exact app-owned 256 KiB selector is required. Other callbacks,
streams, capture, and existing nonzero stacks remain unchanged.

## Actual app-owned 256 KiB playback stack (08:48 ET)

The exact existing native SDL2 app mix callback used the narrowed
selector and the same clean analog-only HAL. Actual HDTV adapter4:
two real app playback cycles completed 288 and 355 callbacks over
3,018 and 3,009 guest ms, 294,912 and 363,520 actual frames,
respectively; every returned callback's semaphore post was drained.
Both real workers used the exact 262,144-byte kernel stack and each
sampled margin was 256,884 bytes. SDL reported actual pause, close,
subsystem quit, and second real open. Actual driver 645 posts, 643
completed waits, four buffer releases, two destroyed semaphores.
Both cycles' available pages 15584 ->15518 ->15584 (device plus
worker). The prior controlled CPU fixture independently establishes
the 64-page reduction from the 512 KiB worker; do not attribute the
whole combined device footprint to stack alone.

The production selector now returns 256 KiB only for the actual
known app-owned exact callback, signed16 stereo 48 kHz and 1024
frames without a conversion stream; all other owners and existing
explicit stack choices remain untouched. Digital output remains
inactive. No physical audible, ideal cadence, or exact pitch claim.
Normal gameplay test remains separate.

To rebuild the app device fixture directly from the promoted source:
```sh
sh port/tests/build_xbox_app_stack_256_qualification.sh NXDK XIPH_PARENT LLVM_BIN EXISTING_XIPH_LIB hdtv NEW_OUT
sh port/tests/build_xbox_app_stack_256_qualification.sh NXDK XIPH_PARENT LLVM_BIN EXISTING_XIPH_LIB composite NEW_OUT
```
Use the actual selected AV adapter at native execution. Both build
profiles use the existing public dependency archives (link only), the
clean analog-only HAL, the exact SDK playback selector and actual SDL
driver metadata owner. The composite profile was separately link-verified
at 256 KiB; its native app-stack test is still pending. Prior clean
analog-only composite qualification remains independent.

Actual V40 normal game used the same 256 KiB app-owned SDK worker and
actual source mixer callbacks, with its separate 256 KiB decoder unchanged.
This verifies the smaller selector in a real game startup, not a campaign
or physical sound claim.

## Actual composite analog cadence A/B (R44 follow-up)

The normal R44 game mixer independently sustained 20,956,160 processed
frames over 437.341 measured host seconds (47,917 frames/host s), same
TID100/epoch1, returned callbacks matching entries. Its actual normal
link uses the generated analog-only HAL and uninstrumented original
SDL Xbox owner. This is application processing cadence, not separately
measured device completion or audible output.

The detached synthetic analog cadence fixture uses two independent
48 kHz S16 stereo, 1024-frame open/play/pause/close/quit cycles, with
genuine SDL driver post, wait, getbuf, play and ownership counts.
The synthetic 750/500 Hz biphasic test signal uses no game media.
Separate named fixture and SDK trace receipts are independently read;
the 1668-byte terminal pairs and 128-byte SDK terminal pairs match
byte-for-byte with final driver counters. The builder defaults to the
unchanged pinned HAL; an optional explicit fence variant changes only
a new private generated HAL copy before normal submit. Both exact
six HAL symbols and the one actual SDL owner are verified by the link.

Rebuild:
```sh
sh port/tests/build_xbox_analog_cadence.sh NXDK LLVM_BIN composite NEW_OUT
sh port/tests/build_xbox_analog_cadence.sh NXDK LLVM_BIN composite OTHER_NEW_OUT fence
```

Actual composite adapter1 baseline linked XBE SHA256
89ef23f84b2c0383176e770f4599c1667db8ea00e40b249e13af2a8252f500d5.
Both actual cycles completed 469 app callbacks each, 470 successful
HAL-originated SDL posts and 469 successful returned waits each, two
real buffers allocated/released per cycle and independent open/close/
quit. First/last stable live host observation windows were 9.673 and
9.656 seconds, 48,166 and 47,829 frames/host second. Nominal QPC windows
9.688/9.621 s, raw tick deltas 7602/7804; clocks are not calibrated.
Live trace counters are sampled individually; exact conservation is
checked only before open and after close. A host cleanup reader error
occurred only after validated duplicate terminal/driver receipts and
result file were preserved; the standalone guest was terminated.

Actual composite adapter1 explicit fence variant linked XBE SHA256
a4e17d43eac5aa74d6963f0ba16a1d41bcdfd0a062628b0351b59b904bdc92ad.
Both actual cycles completed 470/471 app callbacks, 471/472 posts,
470/471 waits, same ownership conditions and independent device close.
Host windows 9.664/9.766 seconds, 48,002/48,126 frames/host second.
Nominal QPC 9.648/9.794 s and tick deltas 7454/8262.
Separate trace identity and duplicate terminal checks passed.
Both variants have near-nominal cadence, so no established output
corruption or evidence requiring the additional fence in production.
The ordinary HAL remains unchanged; digital output remains a stub.
Neither callback cadence nor successful device completion alone proves
physical audible output or exact analog pitch.

## Separate virtual-output observation

The supported installed emulator monitor advertises WAVE capture,
but its actual `query-audiodevs` list is empty both with the original
fixture configuration and with a separate explicit null-audio backend
configuration. Capture requires a real named backend and was not
started. The unchanged baseline fixture separately repeated both
genuine cycles (471/470 callbacks, 472/471 posts and 471/470 waits).
This verifies progression, but not rendered audio. No silent,
invented or fabricated sample result is reported.

A test-only numerical analyzer is included for a future explicitly
selected, self-generated fixture capture. Seven synthetic controls
passed independently, including two known distinct channel signals,
gain-scaled channels, swapped/silent signals and malformed headers.
It accepts only finalized bounded 48 kHz stereo PCM16LE WAVE and
requires at least two seconds of common distinct 750/500 Hz tone
identity at the stated 2 Hz resolution. It exports numerical results,
never waveform samples or audio, and does not imply exact sample
parity or physical-console audibility. Do not use it on game or other
media recordings.


A final ordinary private, fixture-only host virtual-output route was
attempted using the installed PulseAudio local UNIX native protocol and
clocked null sink. Host socket creation returned Operation not permitted;
the isolated daemon was stopped. No monitor connection, stream or WAV
capture was obtained. This is a host capture permission constraint,
not a game/driver signal or silence measurement. No alternative route
was attempted around the denial. Actual previously verified analog
driver callback cadence and device lifecycle remain valid; rendered
signal and hardware output are separately unverified.

## Actual empty application lifecycle A/B repeat

The detached unchanged application mixer/worker and actual baseline
analog SDL/HAL owner were linked with test-local named metadata only.
No source voices, media, or decode inputs were provided. The independent
fixture tests two opens/closes, invalid rate, redundant open/close,
actual empty app mixing, worker wake/join and actual device buffer/
semaphore ownership. Build via
`sh port/tests/build_xbox_empty_audio_lifecycle.sh NXDK XIPH_PARENT LLVM_BIN BASELINE_XIPH_LIB NEW_OUT`.
The unchanged baseline Xiph library is a link dependency only.
Native XBE SHA256 61e547d0e102afee08e5daf0ebebe36453538ba1d0c5c4223680c62b59be2901.
Actual linked exclusive allocator, native atomics, HAL6, SDL audio30 and
named fixture/mixer/worker/device owners.

Actual native Xemu terminal status1, sequence226, two stable 2,676-byte
named receipt reads and independent duplicate 128-byte device receipt.
Both cycles passed all eight checks: exactly32 app callbacks and 32,768
frames per cycle, zero nonzero samples as expected for empty voices,
34 actual posts and 33 returned successful waits per cycle; actual mixer
and worker joined, both 256KiB stacks verified, 32/31 worker idle
iterations, no decoding or cache ownership. Each cycle released both
real buffers and semaphore, quit the audio subsystem, then redundant
close left all counters unchanged. Real available pages before/after/
idle 15,940 for both cycles. This is scoped media-free app resource
lifecycle proof, not rendered output, decoded content or full-game quit.
