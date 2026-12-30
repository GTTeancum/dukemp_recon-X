# Actual SDK audio wait: port integration remains unverified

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
