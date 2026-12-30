# Xbox fixed-function renderer
This target uses the original three GL1 module units, not the host's modern
shader renderer. The host remains unchanged. The pinned external MIT PBGL
checkout is `fgsfdsfgs/pbgl@017ab17c4530bf3e2ad446a50de9b18ea6011548`;
the SDK is NXDK `112f0f4a52076a6db1f8f67c6ca7b118cc9341e9`, pinned LLVM
20.1.8 targeting Pentium III. Downloaded dependency code and compiled
artifacts are not committed.

## Actual native evidence
- Standalone real PBGL smoke rendered red/green textured arrays and blue
  background; all 12 checks passed in Xemu, readback 640x480/pitch2560,
  actual 4 texture units and max texture size4096. No game input or gameplay.
- The source-facing adapter smoke initially held at check18: PBGL forwards
  stride zero literally to NV2A rather than implementing GL's packed stride.
  Corrected to explicit packed stride 12/12/4/8 on real contiguous buffers.
- Fresh adapter smoke then passed all 25 actual native checks. Six synthetic
  rectangles rendered exact red, green, blue, yellow, magenta, cyan; four
  byte source formats plus RGB5, RGBA4, RGB5_A1, ordinary CPU stack arrays
  and nonzero-first/indexed draws. Native framebuffer had width640,
  height480, pitch2560. Actual pixels packed RGBA (little endian):
  `ff0000ff ff00ff00 ffff0000 ff00ffff ffff00ff ffffff00`.
  No game texture or gameplay claim. The native v2 artifact hashes observed
  were XBE `bd606c34ff17a51f74c8b2b9971be11118a839d1b78e95061a01ffd49de868c0`
  and XISO `83190d587fdf890aadf5a12d613055c926ae1e1653dc3c257ea6b152a965b07b`.
- All three original GL translation units cross-compiled successfully;
  game module registration, full XBE link and actual game draw remain ahead.

## Source boundaries
Original GL command ordering, shader pass generation, state changes, cache,
mipmap generation, primitive dispatch and texture ownership stay in the
original GL module. The Xbox overlay replaces only desktop WGL/device
initialization, actual extension selection, presentation and platform
array/pixel address/format adaptation. The original GL dispatch table uses
genuine functions selected from the linked PBGL backend; unsupported optional
WGL, compiled vertex arrays, range draws, compressed textures, automatic SGIS
mipmap and LOD bias are not advertised. Hardware gamma restoration is
unavailable and the original gamma option is read-only.

PBGL receives contiguous copied client arrays, using explicitly checked
ordinary source extents and actual GPU completion before reuse. The pinned
PBGL texture conversion path does not support BGR/BGRA or byte→native 16-bit
pixels; the bridge converts channels/packing before the actual texture calls.
Non-power-of-two textures, unknown source pixel formats and absent allocation
remain explicit holds, rather than silent resize/upload success. Texture
storage and staging allocation cost will need actual 64 MiB performance
qualification. Backend limitations (mips at the max texture extent, raster
states and precision beyond this smoke) remain game-path validation work.

Build using `port/tests/build_xbox_pbgl_smoke.sh NXDK PBGL LLVM_BIN NEW_OUT direct`
or `compat` with known local pinned source checkouts. The result is a native
test image, not a release; the project coordinator runs it in actual Xemu.

## Original graphics options
Xbox's original GL1 target does not need the modern desktop renderer's
replacement render-scale, widescreen-slider and frame-limit cvars.
The existing `--xbox-gl1` overlay selector excludes only the modern
graphics-options group and its replacement functions; unrelated shared
controller and input improvements remain. The original device/renderer,
real mode enumeration, texture quality/detail/filter, presets and effects
are used. Native defaults are `gl` and `640x480x32`; a requested desktop
window is normalized to fullscreen only when the real selected renderer
reports that it cannot render windowed. The gamma slider and its handlers
respect the actual read-only native gamma capability.

Independent source check: original graphics options, renderer interface,
and game module translation units all compile to native Pentium III
COFF; generated host overlay files were byte-identical (298/298) to the
previous integrated host overlay. No graphics menu or actual in-game
setting change has yet been observed. `port/xbox_gl1_ui_overlay.json` is
target-only and included alongside the runtime receipt overlay.
