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
