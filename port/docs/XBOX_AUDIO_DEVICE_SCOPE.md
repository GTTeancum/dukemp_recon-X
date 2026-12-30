# Actual SDK audio wait and Xemu compatibility hold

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
actual buffer lifetime and are not valid fixes. Leave the existing source
path intact while distinguishing emulator limitation from physical console
verification.

## Upstream evidence

The official Xemu issue [#1529](https://github.com/xemu-project/xemu/issues/1529)
reports an NXDK XAudio sample that runs on actual Xbox but stalls in Xemu.
A Nov 25, 2026 report on Xemu0.8.139 says the AC97 buffer-completion
interrupt does not fire and callback-driven playback stays stopped; an
experiment using real descriptor progress still produced no sound, while
ordinary APU emulation worked. Xemu maintainer mborgerson acknowledged the
known issue and planned future work. This is consistent with the direct
HAL and actual SDL2 traces from our Xemu0.8.141 environment. It is not
proof about this game's physical Xbox output, nor a claim that a future
Xemu fix is already installed. Retest the exact genuine driver on physical
Xbox or a verified emulator release with the fix, using independently
licensed/synthetic no-media playback for device qualification before
claiming full sound-enabled game acceptance. The explicit original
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
