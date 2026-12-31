# Reproducible native build recovery (December 30)

A cloud-workspace interruption destroyed the local diagnostic binaries and
unpublished test output. The source repository retained commit
`2f1a4118a0fad5403404bc1bbb5765a58022dd6e`. The following is a fresh
build of that source, not a byte-identical copy of the earlier binary.

Restore the public dependencies pinned in XBOX_CORE_ARCHIVES.md,
XBOX_GL1_BASELINE.md and tests/build_xbox_xiph.sh. Use LLVM 20.1.8 and
NXDK 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 with all eleven
recursive submodule pins, plus the ordinary NXDK SDL2 and USB HID
configuration (`NXDK_ONLY=y NXDK_USB_ENABLE_HID=y`). Build ordinary SDK
host tools, including cxbe and extract-xiso. No source changes to the
public dependencies are required for this baseline. The NXDK, PBGL, FFC
and Xiph dependency identities were independently checked during recovery.

Core configuration selected all twelve ordinary modules, Granny audited
no-exceptions adaptation, strict source texture cache reserve1024 and
its fatal detail, compact ZIP inode, eight-pointer VFS buckets and the
validated original hardware LRU head correction. Persistent abort-reason
option was OFF in the recovered build because its separate diagnostic
owner was not recovered. The actual source fatal guard remains unchanged.
The original pool extent and rendering quality are preserved.

First compile the core at O0 (C and C++ release flags `-O0 -DNDEBUG`) with
the published CMake source build. Enumerate actual original COFF
`.CRT$XCU` relocation records in the ordered input object list and retain
O0 on exactly those original constructor-bearing source files. Construct
a private source-property CMake include using only those actual files
(`set_property(SOURCE <file> APPEND PROPERTY COMPILE_OPTIONS "-O0")`),
then configure a separate release build at `-Os -DNDEBUG` using that
include via CMAKE_PROJECT_INCLUDE. Confirm the compile commands before
building. In the recovered actual build, all 595 source units made 12
archives; exactly 198 constructor-bearing objects matched O0 byte-for-byte
after zeroing only the COFF timestamp. The generated original module
registration table was also identical. No constructor was removed from
or invented for an optimized object.

The published build_xbox_game.sh linked the ordinary 2 MiB primary stack
build with explicit USB keyboard, app128, metadata64, PBKit256 and stage
pressure selector options. Its real exclusive allocator, PBGL texture,
PBKit, SDL audio and HAL audio owner checks all passed. The separate
1536 KiB main stack diagnostic preserves the actual original 2 MiB
production default and applies only the existing
`DUKEMP_XBOX_PRIMARY_STACK_1536_DIAG=1` entry source guard plus matching
`-stack:1572864` link option to the private build. Actual PE/XBE and native
kernel stack bounds must agree; this is not full-campaign stack-depth
qualification. Fresh recovered diagnostic XBE SHA256
`42321b237820bdeb487a032c2372487f51aac7919f66c2d0b52b532868610b12`.

Users provide their own legally obtained original installed game data.
The ordinary entry requires original `prism3d.ini`, `sys/sys.ini` and
`duke/base/db_cor.zipfs`; preserve their original relative paths with
`duke/init.cfg`, original database and data tree. Initial fresh guest
entry genuinely rejected the incomplete disc with stage2/error2. After
restoring the missing two original installed-data markers, the same
binary entered stage7 with actual 64 MiB (16,384 pages), 14,195 free pages,
a kernel-reported 1,572,864-byte primary stack and genuine original source
mount and native PBGL initialization. Actual mode opening sampled
9,132/7,862 available pages, code/source audio selected native SDL2.
This is recovered normal source startup, not yet verified player control
or replay of the lost pre-interruption diagnostic.

No game data, firmware, generated binaries, actual memory dumps, saves,
framebuffer captures or test disc images are distributed through Git.

## Original game module registration and demo startup recovered

The initial incomplete-data run had reached the native renderer, sound
and input registration, but did not run the game module. Its source
boot receipt actually showed `hw_open` returned true, and the standard
USB HID keyboard attached and produced a genuine report. The display
continued presenting with no draws; the last source message said it was
linking `sys/input`, but that message alone was not evidence of an input
fault.

The exact user-supplied disc's original `duke/sys/sys.ini` registers
`sys/skmod` and `duke/sys/duke_base` in source order, and the original
`duke/base/config.cfg` is executed by the original initialization script.
Both data files were missing from the recovered test disc. Put those
unchanged original files back in their installed relative paths; do not
invent module entries or skip the original loader. The same diagnostic
binary then naturally reached native intro source serial489, genuine
rendering and the original demo001 background (e03p01_a02). It completed
that demo's original avatar/camera path and source main-menu script
`ui/scripts/scr_mmenu.sc` at serial594. Genuine USB Up/Return then started
the ordinary New Game path, allocated `e01_intro`, connected, received
spawn ACK and found its avatar (650–653), and read the camera source
script (656). An actual guest reset followed last source659, the intro
story UI request. First-level control and the cause of this reset are
not established. The restored data includes the original demos; their
menu-background world is not a campaign milestone. No manual later
entry, simulated source state, or change to original game code was used.

## Native q4 and recovered story reset classified

With the same exact installed input set, the separate native q4 candidate
actually measured 9,036 / 7,766 available physical pages at the initial
mode boundary, versus the immediately prior same-data q8 8,971 / 7,701:
65 more available pages at both corresponding samples, consistent with
the detached 64-page fixture. This is not a universal memory guarantee.
The q4 launch reached the real original menu/demo and genuine USB New
Game selection, then the original e01_intro avatar and camera script.
It again restarted after the original story UI request. No campaign
control established.

A separate private q4 diagnosis used the test-only CRT abort owner from
`port/tests/xbox_abort_diagnostic`. The detached real synthetic fixture
first proved its original SDK quick-reboot and checksummed file readback.
The game diagnosis left the original engine and renderer source unchanged
and armed the own test record after its genuine home initialization. In
this separate build the original e01_intro avatar, camera and HUD script
actually reached source 665; then the ordinary CRT aborted. The restarted
native test recovered a checksummed actual record, same thread 28 and 76
physical free pages at the abort. The exact linked caller return address
0x28f8a3 was the actual call at 0x28f89e from `xbox_pbgl_compat.obj`'s
shared `hold(const char*)` at 0x28f890, not a presumed UI/input or emulator
fault. The specific renderer hold reason has not yet been determined;
last sampled successful resource receipts cannot establish the actual
failed condition. Keep the original fatal guard intact and diagnose its
literal reason. No first-playable or full campaign claim.

The next exact terminal detail run identified a real GL_OUT_OF_MEMORY
from backing storage for original 256×256 RGB8 level0 with expected
mips, before any upload chunks, while conversion release was true.
At the actual explicit abort 76 physical pages were available. The
pinned backend's full mip chain requires at least 86 pages. See
`port/tests/xbox_abort_diagnostic/README.md` for the independently verified
fixed diagnostic record and reproducible test-only source. This confirms
an actual memory budget failure owned by the port, not a UI, input, or
emulator attribution. Do not reduce original quality, skip the requested
texture, or fake the store/release result. Campaign control remains open.
