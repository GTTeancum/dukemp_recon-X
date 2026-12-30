# Xbox audio path (actual device, callback pending)

The shared port mixer and Xiph Vorbis decoder remain in use. Xbox compiles
that same mixer against NXDK's pinned SDL2, whose original Xbox backend uses
AC97. The device must actually open with driver `xbox`, 48000 Hz signed
16-bit little-endian stereo, and enter its real playing state. Shared
voice/resampling/gain logic runs at the actual physical output rate; only
the final PCM conversion/device API is Xbox-specific. Actual device locks,
semaphore signaling, worker thread creation/join and WAV conversion use
SDL2. The host SDL3 mixer still compiles, with the same mix/voice code.

Dependencies (unmodified separate local source checkouts):
- libogg 1.1.3, `3daf430dd4186a450caaaa8bd19b3ef2942cfe40`
- libvorbis 1.2.0, `aa7deae7d778550e5e9e16d6318c72a1f5f42a99`
- NXDK `112f0f4a52076a6db1f8f67c6ca7b118cc9341e9`, SDK SDL2 Xbox driver.

Official release libogg/libvorbis/libvorbisfile source list (23 C translation
units, including floor0 and floor1) compiled into an actual i386 COFF
archive and linked with SDL2 in native XBE. Optional encoding tools and the
DEBUG_MALLOC pthread diagnostic are not linked. Independent clean build
recipe repeated successfully. No game files or audio assets were used.
The native test generates only a short nonmusical click in WAV and Ogg
formats in its private build directory.

Actual first native Xemu audio attempt: real SDL device ID2, 48000 Hz format
0x8010/S16LE, 2 channels, 1024 samples, driver `xbox` and playing state
verified. **Callback progress was not observed**: no actual callback at the
bounded check, and the diagnostic did not reach final commit before guest
timeout. This is an audio-device initialization checkpoint, not a playback
pass, not audible output, and not game audio. An independent direct SDK
SDL2 diagnostic (no mixer, codec or worker) is prepared to distinguish
device callback delivery from shared mixer behavior. It records a terminal
hold before driver cleanup if callbacks fail to occur. Actual game launch
and other independent runtime work continue while this remains visible.

Rebuild:
`port/tests/build_xbox_xiph.sh NXDK XIPH_PARENT LLVM_BIN NEW_OUT`
builds the pinned production library. Then
`port/tests/build_xbox_audio_smoke.sh NXDK XIPH_PARENT LLVM_BIN XIPH_LIB NEW_OUT`
builds the actual native diagnostic; requires local Python and ffmpeg only
for its synthetic diagnostic click fixture. No generated probe media,
third-party source, game data or binaries belong in Git.

Independent direct SDK SDL2 probe (without any port mixer, decoder, or
worker): actual guest device opened, unpaused and emitted **one genuine
callback** of 4096 bytes containing 128 samples from the synthetic click.
No subsequent callback arrived over 3007ms actual guest elapsed. Terminal
hold4 committed before potentially blocking close. This isolates missing
continuation at the SDK/emulated device boundary rather than demonstrating
a mixer or Xiph decoder fault. The direct documented NXDK XAudio API probe
is built separately to test real hardware-completion callback delivery;
it has no direct MMIO, forced interrupts or simulated completion.

Independent direct documented HAL probe then held after 3018ms actual
guest time: 3 real contiguous 4096-byte buffers allocated/submitted to
XAudio, 0 actual HAL completion callbacks. Outstanding buffers were not
freed. The SDL2 application-level first callback is therefore not evidence
of actual completed native audio consumption. Treat the continued audio
callback/device completion as an explicit emulator/driver hold; no repeated
probe, no fabricated callback, no silent completion and no claim of actual
audible sound. Continue independent original game startup work.

Build recipes for both diagnostic boundary probes are
`port/tests/build_xbox_sdl2_audio_probe.sh NXDK LLVM_BIN NEW_OUT`
and `port/tests/build_xbox_hal_audio_probe.sh NXDK LLVM_BIN NEW_OUT`.
