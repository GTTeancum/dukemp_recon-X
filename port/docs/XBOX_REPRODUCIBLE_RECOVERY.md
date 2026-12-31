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
