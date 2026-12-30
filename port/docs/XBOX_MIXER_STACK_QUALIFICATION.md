# Xbox mixer stack qualification (detached native fixture)

The existing game audio source has a separate decoder worker with an explicit
256 KiB stack. The pinned SDL playback thread uses the XBE's 2 MiB default stack
when the requested size is zero. Its app-owned CPU mixing routine has a fixed
4,312-byte compiled local frame. This fixture checks real CPU callback behavior
on native SDL workers before considering a narrowly scoped playback stack change.
It does not open an audio device, inspect sound assets, transmit samples to a
device, or demonstrate playback or a HAL interrupt.

Build: `port/tests/build_xbox_mixer_stack_probe.sh NXDK XIPH_PARENT LLVM_BIN XIPH_LIB NEW_OUT`.
The script checks the exact source and pinned SDK/Xiph versions. It appends a
test-only include to a private copy of the unchanged port audio unit, and checks
all 21 allocator symbols have one explicit linked owner.

Actual Xemu 0.8.141, 64 MiB, Dec 30 2026, terminal stable receipt, two identical
reads. Both real workers ran the existing CPU mix function 40 times: 40,960
frames, 81,920 comparisons, 1,345 checks and 40 successful matching semaphore
posts per worker. Synthetic constant integer source samples cover mono, stereo
resampling, ring wrap, underflow, silence, legitimate end, saturation, and gain
ramp. No music or game input is needed. Guard words and native thread bounds
passed. The sampled local address was 5,276 bytes below the real stack top in
both cases; this is a sample, not a full high-water scan.

| SDL requested and kernel observed size | Before free pages | Worker live | After joined | Delta |
|---|---:|---:|---:|---:|
| 2 MiB | 15579 | 15067 | 15579 | 512 |
| 512 KiB | 15579 | 15451 | 15579 | 128 |

Actual isolated stack allocation saving: **384 physical pages (1.5 MiB)**.
Both workers released all their observed pages. This does not yet measure
the full game's SDK playback thread, and the production stack change has not
been activated. Any candidate must preserve the real playback driver, callback
identity, device negotiation and other thread owners.

V22 hybrid diagnostic also started naturally to the real title menu with the
original ordered 198 constructor owners, then genuine USB Up/Enter reached
intro HUD script load (source log serial 564). Last display receipt was 95
physical pages; the guest subsequently reset, and the capture segment stopped.
No first playable level, normal campaign checkpoint or physical audio claim.
The native hybrid still requires further qualification. No original source,
content, renderer quality, or previously held overlay change was included.

## V2 selector and actual game playback-thread ownership

The app-specific stack policy is now qualified for the target build. The
SDK generated copy delegates stack size selection after real negotiation and
conversion creation, only when its original size is zero, playback is not
capture, no conversion stream is present, the callback is the actual app
`mix` with null userdata and both specs are exactly 48000 Hz / S16LE / 2
channels / 1024 frames / 4096 bytes. Everything else keeps the original SDK
size. The 2 MiB primary XBE stack and 256 KiB decoder remain unchanged.
The optional SDK trace stays independent; untraced build still uses the
same stack policy.

V2 standalone actual Xemu probe passed all 21 selector controls (including
each mismatching field and unrelated callback), all 40 CPU callbacks per
stack size, identical 81,920 scalar comparisons and the same exact 384 page
difference. The actual V23 private game link retained all 21 allocator, 23
PBGL texture and 30 pinned SDL audio code symbols with their respective
exclusive owners. Real normal startup SDK playback thread ID 96 reported
524,288 bytes, not the 2 MiB prior default. The primary entry and separate
decoder sizes were unchanged. The real title menu appeared. Its stable
same-source-pool sample showed 2191 available pages compared to V22's 1806;
scheduling and cache timings vary, so the isolated 384-page result is the
controlled comparison. An independent untraced combined stack/cache build
also linked and passed those owner checks. The generated default trace-only
mode remains byte-identical to the prior trace source.

The SDK still reached its first real WaitDevice call (phase 13) without a
confirmed return on Xemu; this is **not** an audible playback or HAL completion
claim. No workaround fabricates an interrupt or callback. Campaign proof is
still pending.

After genuine USB Up/Enter, V23 progressed through actual intro avatar/camera
and HUD setup, but the guest reset at the next segment boundary, with 195
available pages in the last display receipt and 5,453,960 referenced audio
cache bytes (compared to 4,554,324 in the prior V22). The controlled saving
is real; subsequent allocations consumed much of the recovered headroom.
No first playable level or normal campaign checkpoint is accepted.

## Actual 128 KiB app-only qualification (09:31 ET)

A separate native CPU A/B with the same exact allocator and same actual
app-owned callback compared 256 KiB and 128 KiB SDK workers. Both
completed 40 real callbacks, 40,960 frames, 81,920 exact scalar
comparisons and 1,345 per-worker checks. All 21 selector controls
passed with no errors. Actual 256 KiB physical pages 15,580 -> 15,516
-> 15,580; 128 KiB 15,580 -> 15,548 -> 15,580, an exact 32-page
difference with full release. Candidate stack 131,072 bytes, sampled
local marker margin 125,796 bytes. No primary or decoder stack change.

The actual clean analog HDTV device fixture independently passed
two sustained cycles, 348 and 377 real app callbacks (725 total,
742,400 frames), 3,020 and 3,009 guest ms, true 131,072-byte worker
stacks, sampled lower margin 125,812 each, and actual pause, close,
drain, release and quit. Each cycle had 15,584 -> 15,550 -> 15,584
physical pages. SDK driver source recorded 728 posts and 726
waits/returns, both semaphore owners and four buffer frees.
This verifies callback ownership/lifecycle, not audible audio or pitch.

Reproduce with `port/tests/build_xbox_app_stack_128_cpu.sh NXDK
XIPH_PARENT LLVM_BIN XIPH_LIB NEW_OUT` and
`port/tests/build_xbox_app_stack_128_device.sh NXDK XIPH_PARENT LLVM_BIN
XIPH_LIB hdtv NEW_OUT`, running actual guest separately. The original
256 fixture and production source remain available unchanged. The
normal game builder accepts explicit `DUKEMP_XBOX_APP_STACK_KIB=128`
and generates the exact narrow selector change in a private copy;
all callback identity, negotiated stream, format, capture and original
SDK stack guards remain unchanged. Absent the opt-in, prior 256 KiB
selector remains. V47 is an actual normal-game candidate; no campaign
acceptance is inferred from these isolated tests.

Normal V47 source independently used the actual 131,072-byte playback
worker through 3,841 SDK callbacks; the actual decoder remained
262,144 bytes. It still held at the same source 256x256 RGB8
64-page storage frontier, free62 after staging retirement. There
were 334 completed logical uploads and 99 sampled source presents.
Different active texture residency spent the independent stack
savings at this boundary; no playable-level claim.
