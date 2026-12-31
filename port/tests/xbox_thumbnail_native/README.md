# Detached native thumbnail parity fixture

This is an isolated synthetic GPU experiment, not a production screenshot
replacement. Its exact original `hbmp_flip`, `hbmp_resample` and RGB copy
reference is generated from the pinned existing source. The fixture uses
no game content or save files. It opens real PBGL twice, draws 16 distinct
RGB tiles each cycle, compares all 24,576 thumbnail bytes and equivalent
BMP payload ordering to the original whole-buffer path, and measures
actual allocator ownership and physical pages. It never emits an image.

Build with the pinned NXDK, PBGL and LLVM directories:

    sh port/tests/xbox_thumbnail_native/build.sh NXDK PBGL LLVM_BIN NEW_OUT

The separate host fixture can be compiled with C++17 and UB trapping:

    c++ -std=c++17 -O2 -fsanitize=undefined -fno-sanitize-recover=all \
        -Iport/platform port/tests/xbox_thumbnail_rgb/test.cpp -o /tmp/thumb-test
    /tmp/thumb-test

Actual host O0/O2 each passed eight RGB dimension cases, 953,409
exact RGB bytes, 578 row reads and 529 bounds/guard checks. The exact
original reference and native fixture were linked with the pinned SDK;
all 21 allocator functions had one explicit owner. Native XBE SHA-256:
`24c20064b6ba0fd67a8276f8f7612d824f3f18882c1ddd0894421dad7debac21`.

Native results must be obtained from the linked terminal receipt, not
inferred from compilation. No production behavior or defaults change
until actual GPU parity and original source publication/lifetime gates
are satisfied.

Actual Xemu terminal PASS: 226 checks, two fully completed open/draw/
readback/present/close cycles, zero GL and guard errors. Each cycle
produced 16 distinct tiles, 64 row reads, 24,576 exact RGB bytes and
24,576 exact BMP-order bytes; both independently established the same
vertical orientation. Two 200-byte terminal reads were identical.

| Physical/CRT observation | Cycle 1 | Cycle 2 |
|---|---:|---:|
| Whole-buffer free pages before → live | 14,530 → 14,303 | 14,529 → 14,302 |
| Whole-buffer actual usable bytes | 925,664 | 925,664 |
| Whole-buffer CRT footprint before → live | 196,608 → 1,122,304 | 196,608 → 1,122,304 |
| Free pages after whole-buffer free/trim | 14,530 | 14,529 |
| Row candidate free pages before → live | 14,530 → 14,530 | 14,529 → 14,529 |
| Row candidate output usable bytes | 24,588 | 24,588 |
| Row candidate CRT footprint before → live | 196,608 → 196,608 | 196,608 → 196,608 |

The 1,920-byte temporary row is caller stack storage, and the reference
thumbnail is retained for both measurements. In this synthetic native
allocation shape, the whole buffer consumed 227 physical pages and the
candidate consumed no additional physical pages. This establishes actual
GPU byte parity and the measured isolated allocation effect, not a
universal production saving or verified gameplay screenshot path.

## Optional production integration candidate

`-DDUKEMP_XBOX_MENU_THUMBNAIL=ON` is an explicit core-only opt-in; it is
OFF by default. The new independent overlay changes only original
`game_callbacks.cpp` and `rend_capture.cpp` under target guards; no
original source file or other default is changed. It gates on the
exact single original named menu callback, actual live 640×480 default
backbuffer, settled mode 7, no pending map request/demo/credits, and
menu-after-capture true with checkpoint-after-capture false. It retains
the existing screenshot callback and queue. All generic screenshots,
multiple callbacks and F5 checkpoint captures retain the original
whole-frame path. It checks the exact buffer identity before/after the
64 real row reads and refuses unexpected callback re-entry. A guarded
completion log is emitted only after the original callback returns.
Original normal Escape queues the screenshot before the callback sets
next mode 10, so the mode-7 gate is consistent with source ordering.

Actual CMake opt-in configured successfully and both real generated
COFF translation units compiled. Independent pinned O0/O2 builds of
both unmodified and disabled candidate source units are byte-identical
after normalizing only the COFF timestamp. ON object builds also passed.
This is a source-compiled candidate, **not yet a linked/normal-game
qualified replacement**. Native production acceptance requires actual
ordinary playable map → Escape → original named screenshot callback and
menu, an observed guarded completion log proving the row branch (not
legacy fallback), and resumed controls or genuine quit. Do not enable
by default or claim the detached measured savings for every scene.

## Exact optional game-link ownership

The feature remains default OFF. The ordinary original module-open graph
is unchanged: the guarded native capture callback is a private static
call from prism3d to duke_base, not a new original DLL dependency.
The option now passes its exact value to the COFF isolation step and
requires both modules. The bridge checks the one definition/import,
rejects foreign owners and non-NXDK use, and only then maps the new
import to the namespaced original callback owner. The default OFF
path does not change the prior symbol map. The host bridge fixture has
32 checks, including invalid ownership and foreign-module cases.

The exact Release -Os/-DNDEBUG R40 compiler commands were independently
reproduced. Raw OFF objects normalize byte-identically to both existing
raw objects and isolated OFF objects normalize byte-identically to the
existing archived members. Actual ON isolated archives retain order and
all 316 other duke_base members and 62 other prism3d members byte-for-byte.
Only 237_game_callbacks.cpp.obj and 043_rend_capture.cpp.obj differ.
Neither object has constructor records. Actual COFF relocations at
0x8c/0x214 resolve the private eligibility call to .duke_base; the callback
pointer at 0x205 resolves the existing namespaced picture_taken, and the
existing prism3d rend_get_image and platform backbuffer owners remain
unchanged.

A separate actual native XBE linked from these two archive replacements
with the same R40 platform objects and settings:
SHA256 851ac85cec51e0ff0987281b45711567dfea81ef9cabfef0ec302a8891292b54.
The map preserves every prior public symbol/owner pair (32,247 before,
32,252 after; five intended additions), with the same 29 constructor
sections and 198 entries. No original source file, game asset, save
or binary is distributed. This is an opt-in **link qualification**,
not normal-game execution or a measured retail memory improvement.
The original callback retains its second 128x64 allocation and remains
the original writer; the observed 227-page detached fixture saving
does not imply an identical saving in actual game use. The later native
test must independently observe original thumbnail write success and
guarded row completion followed by real menu/resume, and verify F5
retains its original full-frame path without the optional marker.

Independent actual PE and archive audit also preserved all 12 module
rows/sentinels, all 3,111 dynamic API symbol/owner identities, 23 existing
receipt roots, and all 198 ordered constructor slot identities.
Normalized full proof SHA256
5ef003e3f9196da82b6502096f9530c1b65cbcfe65e4fe4c152e206643d11a30.
The unchanged table COFF object and ordered archive relocation
symbol/owner manifest were independently compared. The candidate PE
adds 1,024 file bytes and 4,096 mapped image bytes; those are link
measurements, not a native free-page count.

## Actual opt-in game qualification (R44)

The exact R44 linked XBE above was run on a disposable copy of the
verified R40 r4 saved profile, normal original entry, original main
menu, named Load Game card and Play. Actual source connection/camera/
HUD completed, and original intermediate rooftop HUD HP20/pistol31/
nuke1 rendered (present 2654). Original USB Escape input produced source
746 escape, 747 original 128x64 request, 748 original screenshot-write
success, 749 guarded 64-row completion/callback, and 750–751 original
menu. Actual submitted menu present 2732. A fresh USB Escape produced
752 escape / 753–755 original menu teardown/HUD; actual present 2797
restored gameplay. A separate USB Right100 moved Duke in present 2837
with the same HUD and released cleanly. Original F5 then logged
756 quicksave, 757 screenshot, 758 original screenshot-write success,
759–760 original map/sky state saving, with exactly one guarded
thumbnail marker in the entire observed run (the earlier Escape).
USB receipt 9 down/9 up, zero dropped/malformed. This proves actual
opt-in menu screenshot, original writer, return to gameplay and
separate original F5 path for the tested first-map state. It does not
prove all menu/screenshot conditions or quantify in-game physical-page
saving; the source default is still OFF.
