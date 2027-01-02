# Detached native 720p console preference check

This is not game code and must not be included in a game build or release.
It checks only the documented normal Xbox `XC_VIDEO` setting through
public kernel and SDK calls, not raw EEPROM offsets or unrelated settings.
Use a private copied test HDD and EEPROM on Xemu, with a legitimate HDTV
AV pack. Default build is read-only; it reports status3 when the actual
console does not have the desired 720p and widescreen flags. The optional
`--write-private-test-eeprom` build is exclusively for a disposable Xemu
test copy the owner has authorized. It requests the standard 720p and
widescreen flags, clears only conflicting letterbox, preserves all other
video bits, and reads the same setting back. Do not run that variant on
a physical console or the retained original EEPROM. The original game's
resolution must still be selected through its normal Graphics menu.

Build using the pinned SDK and LLVM:
`build.sh NXDK LLVM_BIN NEW_OUT [--write-private-test-eeprom]`.
Read only the exact `_duke_video_pref` symbol in the produced map. Require
two identical 76-byte native records with magic DUKE/PREF/V720/RCPT,
version1, size76, even terminal seq2. Words7–18 are status, query NTSTATUS,
type, length, original video flags, wanted flags, save NTSTATUS, verify
NTSTATUS, verified flags, actual encoder settings, number of real SDK
32-bit/60-Hz modes, and whether 1280x720 is listed.

- Status1: real ordinary video preference already correct and SDK
  encoder/list confirms 720p support. No write in this branch.
- Status2: write-enabled variant changed the private copy and read back
  the exact wanted flags. Reboot the same copy before checking status1.
- Status3: read-only variant reports configuration is missing; no write.
- Status10–14: explicit failures; never infer mode availability from them.

No assets, game save changes, original firmware, or executable output are
committed. This fixture establishes console configuration only; it does
not prove a genuine game frame, 720p player control or 30 FPS.

## Actual native verification, January 1 evening

The reconstructed combined D16 game exposed only 640x480 in the original
Graphics menu on the supplied widescreen-control EEPROM copy. The detached
fixture's two identical terminal records proved the actual video flag was
`0x00010000`: widescreen, without 720p. The authorized write-enabled private
copy returned status2, query/save/verify NTSTATUS0, type4, length4, and
exact readback `0x00030000`. Rebooting the same copied test EEPROM returned
status1, the same original/wanted/readback bits, actual encoder `0x430104`,
three standard SDK 32-bit/60-Hz modes and a positive 1280x720 listing.
Both bounded emulator runs exited0. The user-provided original EEPROM
remained byte-identical. No raw EEPROM patching or game settings edits.
The default read-only source builds without any `ExSaveNonVolatileSetting`
import; the explicitly enabled build's normalized i386 COFF owner matched
the exact native-tested write-enabled object. The read-only build is
compile/import qualified, not separately boot-tested. These are native
console preference checks, not game mode or gameplay success.
