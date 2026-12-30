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

The actual v2 GPU buffer capture SHA256 is
bf9f65276e3ca2667af858bc7a44396bb6ebb4494cc27766b3f72e7f30517099.
Additional real Xemu window/controller lifecycle fixtures v1 and final v2
both passed all 13 checks: real PBGL display token, two physically
enumerated modes, live 640x480 buffer, actual focus event, actual SDL2
Xbox controller subsystem initialization, and real shutdown. Controller
connected count was zero in this emulator run, so no physical button,
axis or rumble success is claimed. Reproduce via
port/tests/build_xbox_window_controller_smoke.sh with the pinned
SDK/PBGL/LLVM. The game-facing renderer's final source state restoration
and correct pre-present optional observer were compiled into the actual
original GL archive 853df6662842379456819088d97682b1dd12ebc81d37f72af2bcec39bd8d0e0b.
