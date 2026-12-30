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
